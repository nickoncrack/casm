#include <stdio.h>

#include <io.h>
#include <int.h>
#include <alu.h>
#include <memory.h>
#include <micro_ops.h>

#define ENQUEUE_FETCH(n) \
    static MicroOperation n; \
    n.opcode = MOP_FETCH; \
    enqueue(&n); \
    __int_fetched_bytes += 4;


struct operand_information {
    int8_t operand_count;

    bool allows_dereferences;
    bool allows_displacement;
    bool operand1_immediate;
    bool operand2_immediate;
};

extern uint32_t registers[8];
extern uint64_t fetch_register;
extern uint32_t flags, ip;
extern uint8_t __buffered_bytes;
extern bool __int_exec_completed;

/*
    This register is needed in order to be able to enqueue write operations
    that have as destination an unresolved registers. These operations can point
    to this register which is eventually filled with the destination register at runtime
    by resolve_operand()
*/
uint8_t __int_register_register = 0;


/*
    Instructions that have unsupported flags enabled will ignore those flags and execute without them.
    i.e. if jmp has the dereference flag, it will be ignored
*/
static struct operand_information __int_operand_information[] = {
    [0x00] = { 0 },                             // NOP
    [0x01] = { -1 },
    [0x02] = { 2, true, true, false, true },    // ADD
    [0x03] = { 2, true, true, false, true },    // MOV
    [0x04] = { 2, true, true, true, true },     // CMP
    [0x05] = { 1, false, false, true, false },  // JZ
    [0x06] = { 1, false, false, true, false },  // JNZ
    [0x07] = { 1, false, false, true, false },  // JE
    [0x08] = { 1, false, false, true, false },  // JNE
    [0x09] = { 1, false, false, true, false },  // JG
    [0x0A] = { 1, false, false, true, false },  // JGE
    [0x0B] = { 1, false, false, true, false },  // JL
    [0x0C] = { 1, false, false, true, false },  // JLE
    [0x0D] = { 1, true, false, true, false },   // PUSH
    [0x0E] = { 1, false, false, false, false }, // POP
    [0x0F] = { 1, false, false, true, false },  // CALL
    [0x10] = { 0 },                             // RET
    [0x11] = { 1, false, false, true, false },  // JMP
    [0x12] = { 1, false, false, true, false },  // LIDT
    [0x13] = { 1, false, false, true, false },  // INT
    [0x14] = { 0 },                             // CLI
    [0x15] = { 0 },                             // STI
    [0x16] = { 2, true, true, false, true },    // SUB
    [0x17] = { 2, false, false, false, true },  // DIV
    [0x18] = { -1 },
    [0x19] = { -1 },
    [0x1A] = { 2, true, true, false, true },    // MUL
    [0x1B] = { 0 },                             // IRET
    [0x1C] = { 0 },                             // PUSHA
    [0x1D] = { 0 },                             // POPA
    [0x1E] = { 2, false, false, false, true },  // OR
    [0x1F] = { 2, false, false, false, true },  // XOR
    [0x20] = { 1, false, false, false, false }, // NOT
    [0x21] = { 2, false, false, false, true },  // AND
    [0x22] = { 2, false, false, false, true },  // LSH
    [0x23] = { 2, false, false, false, true },  // RSH
    [0x24] = { -1 },
    [0x25] = { 0 },                             // LPT
    [0x26] = { 1, false, false, true, false },  // JC
    [0x27] = { 1, false, false, true, false },  // JNC
    [0x28] = { 1, false, false, true, false },  // JV
    [0x29] = { 1, false, false, true, false },  // JNV
    [0x2A] = { 1, false, false, true, false },  // JP
    [0x2B] = { 1, false, false, true, false },  // JN
};

extern uint8_t fetchr_consume8();
extern uint32_t fetchr_consume32();

// decode fetched instruction from the fetch register
// TODO: fetch the required amount of bytes in dereferences depending on width
void decode_instruction() {
    uint8_t byte1 = fetchr_consume8(); // opcode and imm flags
    uint8_t byte2 = fetchr_consume8(); // dereference, width and displacement flags

    uint8_t opcode  = (byte1 & 0b11111100) >> 2;
    uint8_t imm     = (byte1 & 0b00000011) >> 0;

    uint8_t deref   = (byte2 & 0b11000000) >> 6;
    uint8_t width   = (byte2 & 0b00111100) >> 2;
    uint8_t disp    = (byte2 & 0b00000011) >> 0;

    bool imm_op1 = imm >> 1;
    bool imm_op2 = imm & 1;
    bool deref_op1 = deref >> 1;
    bool deref_op2 = deref & 1;
    bool disp_op1 = disp >> 1;
    bool disp_op2 = disp & 1;

    uint8_t d1, d2;
    enum op_resolve_type dst_res = 0;
    enum op_resolve_type src_res = 0;

    if (opcode > 0x2B || __int_operand_information[opcode].operand_count == -1) {
        __buffered_bytes++;
        ip -= __buffered_bytes;
        throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
        return;
    }

    static MicroOperation op1, op2;

    // enqueue operand processing
    if (__int_operand_information[opcode].operand_count >= 1) {
        /*
            Since the fetches are enqueued, they do not increase __buffered_bytes,
            so the ENQUEUE_FETCH macro increases __int_fetched_bytes by the fetch width
            in order to be able to calculate the total bytes that will have been fetched
            by the execution the MOP_FETCH operations
        */
        uint8_t __int_fetched_bytes = 0;

        // enqueue required fetch operations for the first operand
        if (imm_op1) { // 4 bytes required
            // Instructions that don't allow immediates in the source opeand accept the dereference of an immediate
            if (!__int_operand_information[opcode].operand1_immediate && !deref_op1) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }

            // fetch required bytes and increase __int_fetched_bytes 
            if (__buffered_bytes < 4) {
                ENQUEUE_FETCH(fetch_imm_op1);
            }

            dst_res = RES_FETCH_IMM32;
        } else { // register, 1 byte required
            if (__buffered_bytes == 0) {
                ENQUEUE_FETCH(fetch_reg_op1);
            }

            /*
                dst_res is set to RES_FETCH_REGISTER_DST, which is separate from RES_FETCH_REGISTER.
                RES_FETCH_REGISTER_DST is used when the to be fetched register is the instruction's destination register.
                The destination register must be stored in __int_register_register in order to have the destination stored
                so that the result of the instruction can be written to it.

                A boolean parameter in resolve_operand determining whether the to be fetched register is used as a destination
                is not sufficient, as this flag can be only set when the **MICRO OPCODE'S** destination is being resolved. When the
                register is first fetched, it is being written to __int_op1 so MOP_WRITE_REGISTER is invoked where the micro operation's
                destination is __int_op1 and the source is the **INSTRUCTION'S** destination.
            */
            dst_res = RES_FETCH_REGISTER_DST;
        }

        // enqueue required fetch operations for the second operand
        if (__int_operand_information[opcode].operand_count == 2) {
            if (imm_op2) {
                if (!__int_operand_information[opcode].operand2_immediate && !deref_op2) {
                    __buffered_bytes++;
                    ip -= __buffered_bytes;
                    throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                    return;
                }

                uint8_t imm_op2_required_bytes = 4;
                if (imm_op1) imm_op2_required_bytes += 4;
                else imm_op2_required_bytes++;

                if (__buffered_bytes + __int_fetched_bytes < imm_op2_required_bytes) {
                    ENQUEUE_FETCH(fetch_imm_op2);
                }

                src_res = RES_FETCH_IMM32;
            } else {
                uint8_t reg_op2_required_bytes = 1;
                if (imm_op1) reg_op2_required_bytes += 4;
                else reg_op2_required_bytes++;

                if (__buffered_bytes + __int_fetched_bytes < reg_op2_required_bytes) {
                    ENQUEUE_FETCH(fetch_reg_op2);
                }

                src_res = RES_FETCH_REGISTER;
            }
        }
        
        op1.opcode = MOP_WRITE_REGISTER;
        op1.dst_res = RES_REGISTER;
        op1.dst = &__int_op1;

        op2.opcode = MOP_WRITE_REGISTER;
        op2.dst_res = RES_REGISTER;
        op2.dst = &__int_op2;

        if (dst_res != 0 && deref_op1) {
            if (!__int_operand_information[opcode].allows_dereferences) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }
            // TOOO: MOV does not need to read the destination operand
            static MicroOperation memory_read1;
            memory_read1.opcode = MOP_READ_MEMORY;
            memory_read1.dst_res = dst_res; // read address resolve type
            enqueue(&memory_read1);

            op1.src_res = RES_REGISTER;
            op1.src.reg = &memory_data_register;
            enqueue(&op1);
        } else if (dst_res != 0) {
            op1.src_res = dst_res;
            enqueue(&op1);
        }

        if (src_res != 0 && deref_op2) {
            if (!__int_operand_information[opcode].allows_dereferences) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }

            static MicroOperation memory_read2;
            memory_read2.opcode = MOP_READ_MEMORY;
            memory_read2.dst_res = src_res;
            enqueue(&memory_read2);

            op2.src_res = RES_REGISTER;
            op2.src.reg = &memory_data_register;
            enqueue(&op2);
        } else if (dst_res != 0) {
            op2.src_res = src_res;
            enqueue(&op2);
        }
    } else { // Instruction has no operands
        /*
            0 operand instructions are 1 byte long, however, the decode operation consumes
            2 bytes. Therefore, if the instruction is 1 byte long, repurpose the second consumed byte.
        */
        __buffered_bytes++;
    }

    switch (opcode) {
        case 0x00: { // nop
            return;
        }

        case 0x02: { // ADD
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_ADD, do_add);

            // write the result
            if (deref_op1) {
                write_result.opcode = MOP_WRITE_MEMORY;
                write_result.dst_res = RES_REGISTER;
                write_result.src_res = RES_REGISTER;

                // MAR has not been changed since the last read
                write_result.dst = &memory_addr_register;
                write_result.src.reg = &__int_alu_result;
            } else {
                // write the result to the register
                write_result.opcode = MOP_WRITE_REGISTER;
                write_result.dst_res = RES_REGISTER;
                write_result.src_res = RES_REGISTER;

                write_result.dst = (uint32_t *) &__int_register_register;
                write_result.src.reg = &__int_alu_result;
            }

            enqueue(&write_result);
            return;
        }

        case 0x03: { // MOV
            static MicroOperation do_mov;
            do_mov.src_res = RES_REGISTER;
            do_mov.src.reg = &__int_op2;

            if (deref_op1) {
                do_mov.opcode = MOP_WRITE_MEMORY;
                do_mov.dst_res = RES_REGISTER;
                do_mov.dst = &memory_addr_register;
            } else {
                do_mov.opcode = MOP_WRITE_REGISTER;
                do_mov.dst_res = RES_REGISTER;
                do_mov.dst = (uint32_t *) &__int_register_register;
            }

            enqueue(&do_mov);
            return;
        }

        case 0x04: { // CMP
            /*
                The CMP instruction performs a subtraction between the 2 operands without saving the result
                in order to modify the flags accordingly.
            */

            DO_ALU_INVOKE(ALU_SUB, do_sub);
            return;
        }

        /* conditional jumps */

        case 0x0D: { // PUSH
            static MicroOperation set_mar, set_mdr,
                                  do_write_to_stack,
                                  mov_op1_sp, mov_op2_4,
                                  mov_sp_alu;
            
            // mov mar, sp
            set_mar.opcode = MOP_WRITE_REGISTER;
            set_mar.dst_res = RES_REGISTER;
            set_mar.src_res = RES_REGISTER;
            set_mar.dst = &memory_addr_register;
            set_mar.src.reg = &registers[REGISTER_SP];
            enqueue(&set_mar);

            // mov mdr, op1
            set_mdr.opcode = MOP_WRITE_REGISTER;
            set_mdr.dst_res = RES_REGISTER;
            set_mdr.src_res = RES_REGISTER;
            set_mdr.dst = &memory_data_register;
            set_mdr.src.reg = &__int_op1;
            enqueue(&set_mdr);

            // movd [mar], mdr
            do_write_to_stack.opcode = MOP_WRITE_MEMORY;
            enqueue(&do_write_to_stack);

            // mov op1, sp
            mov_op1_sp.opcode = MOP_WRITE_REGISTER;
            mov_op1_sp.dst_res = RES_REGISTER;
            mov_op1_sp.src_res = RES_REGISTER;
            mov_op1_sp.dst = &__int_op1;
            mov_op1_sp.src.reg = &registers[REGISTER_SP];
            enqueue(&mov_op1_sp);

            // mov op2, 4
            mov_op2_4.opcode = MOP_WRITE_REGISTER;
            mov_op2_4.dst_res = RES_REGISTER;
            mov_op2_4.src_res = RES_IMMEDIATE;
            mov_op2_4.dst = &__int_op2;
            mov_op2_4.src.value = 4;
            enqueue(&mov_op2_4);

            // res = sub op1, op2
            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_SUB, dec_sp);

            // mov sp, res
            mov_sp_alu.opcode = MOP_WRITE_REGISTER;
            mov_sp_alu.dst_res = RES_REGISTER;
            mov_sp_alu.src_res = RES_REGISTER;
            mov_sp_alu.dst = &registers[REGISTER_SP];
            mov_sp_alu.src.reg = &__int_alu_result;
            enqueue(&mov_sp_alu);

            return;
        }

        /* POP */
        /* CALL */
        /* RET */
        
        case 0x11: { // JMP
            static MicroOperation mov_ip_op1;
            mov_ip_op1.opcode = MOP_WRITE_REGISTER;
            mov_ip_op1.dst_res = RES_REGISTER;
            mov_ip_op1.src_res = RES_REGISTER;
            mov_ip_op1.dst = &ip;
            mov_ip_op1.src.reg = &__int_op1;
            enqueue(&mov_ip_op1);

            return;
        }

        /* LIDT */
        /* INT */
        
        case 0x14: { // CLI
            static MicroOperation set_op1;
            set_op1.opcode = MOP_WRITE_REGISTER;
            set_op1.dst_res = RES_REGISTER;
            set_op1.src_res = RES_IMMEDIATE;
            set_op1.dst = &__int_op1;
            set_op1.src.value = 0b0000000000010000;
            enqueue(&set_op1);

            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_AND, and_flags);

            return;
        }

        case 0x15: { // STI
            static MicroOperation set_op1;
            set_op1.opcode = MOP_WRITE_REGISTER;
            set_op1.dst_res = RES_REGISTER;
            set_op1.src_res = RES_IMMEDIATE;
            set_op1.dst = &__int_op1;
            set_op1.src.value = 0b0000000000010000;
            enqueue(&set_op1);

            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_OR, or_flags);

            return;
        }

        case 0x16: { // SUB
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_SUB, do_sub);

            // write the result
            if (deref_op1) {
                write_result.opcode = MOP_WRITE_MEMORY;
                write_result.dst_res = RES_REGISTER;
                write_result.src_res = RES_REGISTER;

                // MAR has not been changed since the last read
                write_result.dst = &memory_addr_register;
                write_result.src.reg = &__int_alu_result;
            } else {
                // write the result to the register
                write_result.opcode = MOP_WRITE_REGISTER;
                write_result.dst_res = RES_REGISTER;
                write_result.src_res = RES_REGISTER;

                write_result.dst = (uint32_t *) &__int_register_register;
                write_result.src.reg = &__int_alu_result;
            }

            enqueue(&write_result);
            return;
        }

        /* DIV */
        
        case 0x18: { // IN
            static MicroOperation do_in;
            do_in.opcode = MOP_IO_IN;
            enqueue(&do_in);

            return;
        }

        case 0x19: {
            static MicroOperation do_out;
            do_out.opcode = MOP_IO_OUT;
            enqueue(&do_out);

            return;
        }

        /* MUL */
        
        case 0x1B: { // IRET
            DO_POP(1);
            DO_MOV_RR(flags, memory_data_register, mov_flags_mdr);

            DO_POP(2);
            // DO_MOV_RR(ip, memory_data_register, mov_ip_mdr);
            DO_JUMP_R(memory_data_register, jmp_mdr);

            return;
        }

        /* PUSHA */
        /* POPA */

        case 0x1E: { // OR
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_OR, do_or);

            write_result.opcode = MOP_WRITE_REGISTER;
            write_result.dst_res = RES_REGISTER;
            write_result.src_res = RES_REGISTER;
            write_result.dst = (uint32_t *) &__int_register_register;
            write_result.src.reg = &__int_alu_result;
            enqueue(&write_result);

            return;
        }

        case 0x1F: { // XOR
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_XOR, do_xor);

            write_result.opcode = MOP_WRITE_REGISTER;
            write_result.dst_res = RES_REGISTER;
            write_result.src_res = RES_REGISTER;
            write_result.dst = (uint32_t *) &__int_register_register;
            write_result.src.reg = &__int_alu_result;
            enqueue(&write_result);

            return;
        }

        case 0x21: { // AND
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_AND, do_and);

            write_result.opcode = MOP_WRITE_REGISTER;
            write_result.dst_res = RES_REGISTER;
            write_result.src_res = RES_REGISTER;
            write_result.dst = (uint32_t *) &__int_register_register;
            write_result.src.reg = &__int_alu_result;
            enqueue(&write_result);

            return;
        }

        case 0x2B: {
            __int_exec_completed = true;
            return;
        }

        /* LSH */
        /* RSH */

        /* conditional jumps */
    }
}