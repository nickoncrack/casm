#include <io.h>
#include <int.h>
#include <alu.h>
#include <memory.h>
#include <micro_ops.h>


uint64_t fetch_register = 0;
uint8_t __buffered_bytes = 0;

uint32_t __int_op1, __int_op2;
uint32_t __int_alu_result;

extern uint32_t ip, flags;
extern uint32_t interrupt_mask_register;
extern uint32_t interrupt_status_register;
extern uint32_t registers[8];
extern uint8_t __int_register_register;


uint8_t fetchr_consume8() {
    uint8_t value = (uint8_t) (fetch_register >> 56);

    fetch_register <<= 8;
    __buffered_bytes--;

    return value;
}

uint32_t fetchr_consume32() {
    uint32_t value = (uint32_t) (fetch_register >> 32);

    fetch_register <<= 32;
    __buffered_bytes -= 4;

    return value;
}


extern void clock_init();
extern void decode_instruction();

void enqueue_next_instruction() {
    queue_clear(); // clean up from previous instruction

    static MicroOperation fetch1;
    static MicroOperation decode;

    fetch1.opcode = MOP_FETCH;
    decode.opcode = MOP_DECODE;

    /*
        The decoder needs 2 bytes of the instruction string in order to generate the
        instruction's microcode.

        For 0 operand instructions it needs 1 byte but comparing the available
        fetched bytes with 2 is faster than checking the opcode and how many operands it expects.
    */
    if (__buffered_bytes < 2) {
        enqueue(&fetch1);
    }
    enqueue(&decode);

    clock_init();
    return;
}

uint32_t resolve_operand(MicroOperation *op, bool dst) {
    enum op_resolve_type resolve = (dst) ? op->dst_res : op->src_res;
    
    // printf("resolve_operand(): Resolve type: %d\n", resolve);

    switch (resolve) {
        case RES_REGISTER: {
            if (dst) {
                if (op->dst == (uint32_t *) &__int_register_register) {
                    return registers[__int_register_register];
                }

                return *(op->dst);
            }
            return *(op->src.reg);
        }

        case RES_IMMEDIATE: {
            if (dst) return *(op->dst);
            return op->src.value;
        }

        /*
            Registers passed as instruction operands are: A-F, sp and bp, therefore accessible
            via the registers[] array

            TODO: move bp and sp to the registers array
        */
        case RES_FETCH_REGISTER: {
            uint8_t index = fetchr_consume8();
            if (dst) __int_register_register = index;

            return registers[index];
        }

        case RES_FETCH_REGISTER_DST: {
            uint8_t index = fetchr_consume8();
            __int_register_register = index;

            return registers[index];
        }

        case RES_FETCH_IMM8: {
            return fetchr_consume8();
        }

        case RES_FETCH_IMM32: {
            return fetchr_consume32();
        }
    }
}

uint8_t __crt_mop_cycle_cost = 0;

void exec_micro_op(MicroOperation *op) {
    __crt_mop_cycle_cost = 0;

    if (op->opcode >= MOP_ALU_INVOKE) {
        bool set_flags = true;

        enum alu_operation operation = op->opcode - MOP_ALU_INVOKE;
        if (op->opcode > ALU_LNOT + MOP_ALU_INVOKE) {
            operation = (uint8_t) ~(op->opcode - MOP_ALU_INVOKE);
            set_flags = false;
        }

        debug_print(
            DEBUG_SHOW_MOPS,
            "Executing MOP_ALU_INVOKE\n"
        );

        alu_invoke(operation, set_flags);
        
        debug_print(
            DEBUG_SHOW_ALU_RES,
            "ALU result (0x%08x, 0x%08x) = 0x%08x\n", __int_op1, __int_op2, __int_alu_result
        );

        __crt_mop_cycle_cost = 1;
        return;
    }

    switch (op->opcode) {

        // <4 byte instructions ??
        case MOP_FETCH: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_FETCH\n"
            );

            memory_addr_register = ip;
            memory_write = false;
            memory_request();

            if (__buffered_bytes <= 4) {
                fetch_register |= (uint64_t) memory_data_register << (32 - 8 * __buffered_bytes);
                __buffered_bytes += 4;
                ip += 4;
            } else if (__buffered_bytes < 8) {
                // the buffer can't fit the entire MDR, fill the vacant bytes and discard the rest.
                uint8_t right_shift_length = 8 - __buffered_bytes;

                fetch_register |= (uint64_t) memory_data_register >> (8 * right_shift_length);
                __buffered_bytes = 8;
                ip += right_shift_length;
            }

            __crt_mop_cycle_cost = 1;

            break;
        }

        case MOP_DECODE: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_DECODE (IP = 0x%08x)\n", ip
            );

            decode_instruction();
            __crt_mop_cycle_cost = 1;

            break;
        }

        case MOP_READ_MEMORY: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_READ_MEMORY\n"
            );

            memory_write = false;
            memory_request();
            
            __crt_mop_cycle_cost = 1;
            break;
        }

        case MOP_WRITE_MEMORY: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_WRITE_MEMORY\n"
            );

            memory_write = true;
            memory_request();

            __crt_mop_cycle_cost = 1;
            break;
        }

        case MOP_WRITE_REGISTER: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_WRITE_REGISTER\n"
            );

            if (op->dst == (uint32_t *) &__int_register_register) {
                registers[__int_register_register] = resolve_operand(op, false);
            } else {
                *(op->dst) = resolve_operand(op, false);
            }
            break;
        }

        case MOP_JUMP: {
            /*
                A jump is separate from just using MOP_WRITE_REGISTER with the instruction pointer
                as destination as a jump needs to clear the fetch register.
            */
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_JUMP\n"
            );

            ip = resolve_operand(op, true);
            __buffered_bytes = 0;
            fetch_register = 0;

            debug_print(
                DEBUG_SHOW_JUMPS,
                "Jumping to 0x%08X\n", ip
            );

            break;
        }

        case MOP_JUMP_IF_Z: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executiong MOP_JUMP_IF_Z\n"
            );

            uint32_t temp = resolve_operand(op, true);
            uint32_t cond = resolve_operand(op, false);

            if (!cond) {
                ip = temp;
                __buffered_bytes = 0;
                fetch_register = 0;

                debug_print(
                    DEBUG_SHOW_JUMPS,
                    "Jumping to 0x%08x\n", ip
                );
            }

            break;
        }

        case MOP_EFF_ADDR: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_EFF_ADDR\n"
            );

            uint32_t op1 = resolve_operand(op, true);
            int32_t op2 = resolve_operand(op, false);

            memory_addr_register = op1 + op2;

            break;
        }

        case MOP_IO_IN: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_IO_IN\n"
            );

            break;
        }

        case MOP_IO_OUT: {
            debug_print(
                DEBUG_SHOW_MOPS,
                "Executing MOP_IO_OUT 0x%08x, 0x%08x\n",
                __int_op1, __int_op2
            );

            io_write(__int_op1, __int_op2);

            break;
        }

        default: {
            break;
        }
    }
}