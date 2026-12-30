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

    int8_t dst_size;
    int8_t src_size;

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
extern uint32_t interrupt_descriptor_table_register;

/*
    This register is needed in order to be able to enqueue write operations
    that have as destination an unresolved registers. These operations can point
    to this register which is eventually filled with the destination register at runtime
    by resolve_operand()
*/
uint8_t __int_register_register = 0;

/*
    An internal register that temporarily stores the address of the destination operand in the case
    that it is a memory dereference.
*/
static uint32_t __int_dst_addr = 0; // ??

/*
    Instructions that have unsupported flags enabled will ignore those flags and execute without them.
    i.e. if jmp has the dereference flag, it will be ignored
*/
static struct operand_information __int_operand_information[] = {
    [0x00]      = { -1 },
    [I_ADD]     = { 2, 4, 4, true, true, false, true },
    [I_MOV]     = { 2, 4, 4, true, true, false, true },
    [I_CMP]     = { 2, 4, 4, false, false, true, true },
    [I_JCC]     = { 1, 4, 0, false, false, true, false },
    [I_PUSH]    = { 1, 4, 0, false, false, true, false },
    [I_POP]     = { 1, 4, 0, false, false, false, false },
    [I_CALL]    = { 1, 4, 0, false, false, true, false },
    [I_RET]     = { 0 },
    [I_JMP]     = { 1, 4, 0, false, false, true, false },
    [I_LIDT]    = { 1, 4, 0, false, false, true, false },
    [I_INT]     = { 1, 1, 0, false, false, true, false },
    [I_CLI]     = { 0 },
    [I_STI]     = { 0 },
    [I_SUB]     = { 2, 4, 0, true, true, false, true },
    [I_DIV]     = { 2, 4, 4, false, false, false, true },
    [I_IN]      = { 2, 4, 1, false, false, false, true },
    [I_OUT]     = { 2, 1, 4, false, false, true, true },
    [I_MUL]     = { 2, 4, 4, false, false, false, true },
    [I_IRET]    = { 0 },
    [I_PUSHA]   = { 0 },
    [I_POPA]    = { 0 },
    [I_XOR]     = { 2, 4, 4, false, false, false, true },
    [I_AND]     = { 2, 4, 1, false, false, false, true },
    [I_LSH]     = { 2, 1, 4, false, false, false, true },
    [I_RSH]     = { 2, 4, 4, false, false, false, true },
    [I_INVLPG]  = { 1, 4, 0, false, false, true, false },
    [0x1C]     = { 0 }
};

extern uint8_t fetchr_consume8();
extern uint32_t fetchr_consume32();

// decode fetched instruction from the fetch register
// TODO: fetch the required amount of bytes in dereferences depending on width
// TODO: instructions that dont allow dereferences do not have a postfix
void decode_instruction() {
    uint8_t byte1 = fetchr_consume8(); // opcode, addressing mode and imm flags
    uint8_t byte2 = fetchr_consume8(); // dereference, width and displacement flags OR operand OR jump condition

    // Relative addressing is used on a memory dereference, a jump or call instruction
    uint8_t opcode  = (byte1 & 0b11111000) >> 3;
    uint8_t rel     = (byte1 & 0b00000100) >> 2;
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

    debug_print(
        DEBUG_SHOW_DECODE,
        "DECODE: op=%02x, imm1=%d, imm2=%d, deref1=%d, deref2=%d\n",
        opcode, imm_op1, imm_op2, deref_op1, deref_op2
    );

    uint8_t d1, d2;
    enum op_resolve_type dst_res = 0;
    enum op_resolve_type src_res = 0;

    if (opcode > 0x1C || __int_operand_information[opcode].operand_count == -1) {
        __buffered_bytes++;
        ip -= __buffered_bytes;
        throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
        return;
    }

    /*
        Instructions that don't allow dereferences don't have a postfix
        Jcc is the exception: it repurposes the postfix to include the jump condition
    */
    if (!__int_operand_information[opcode].allows_dereferences && __int_operand_information[opcode].operand_count >= 1 && opcode != I_JCC) {
        __buffered_bytes++;

        // place the consumed byte back to the fetch register
        fetch_register >>= 8;
        fetch_register |= ((uint64_t) byte2 << 56);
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

        uint8_t dst_length = __int_operand_information[opcode].dst_size;
        uint8_t src_length = __int_operand_information[opcode].src_size;

        // enqueue required fetch operations for the first operand
        if (imm_op1) {
            // Instructions that don't allow immediates in the source opeand accept the dereference of an immediate
            if (!__int_operand_information[opcode].operand1_immediate && !deref_op1) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }

            // fetch required bytes and increase __int_fetched_bytes 
            if (__buffered_bytes < dst_length) {
                ENQUEUE_FETCH(fetch_imm_op1);
            }

            dst_res = (dst_length == 4) ? RES_FETCH_IMM32 : RES_FETCH_IMM8;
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

        op1.opcode = MOP_WRITE_REGISTER;
        op1.dst_res = RES_REGISTER;
        op1.dst = &__int_op1;

        /*
            Consume the first operand and enqueue its operations now to prevent
            fetch register overflowing
        */
        if (dst_res != 0 && deref_op1) {
            if (!__int_operand_information[opcode].allows_dereferences) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }

            // TODO: figure out where to place the calculated effective address
            if (rel) {
                static MicroOperation get_eff_addr;
                get_eff_addr.opcode = MOP_EFF_ADDR;
                get_eff_addr.dst_res = dst_res;
                get_eff_addr.src_res = RES_IMMEDIATE;
                get_eff_addr.src.value = ip - __buffered_bytes - 2;
                enqueue(&get_eff_addr);
            } else {
                static MicroOperation set_mar;
                set_mar.opcode = MOP_WRITE_REGISTER;
                set_mar.dst_res = RES_REGISTER;
                set_mar.dst = &memory_addr_register;
                set_mar.src_res = dst_res;
                enqueue(&set_mar);
            }

            DO_MOV_RR(__int_dst_addr, memory_addr_register, set_dst);

            // TOOO: MOV does not need to read the destination operand
            static MicroOperation memory_read1;
            memory_read1.opcode = MOP_READ_MEMORY;
            enqueue(&memory_read1);

            op1.src_res = RES_REGISTER;
            op1.src.reg = &memory_data_register;
            enqueue(&op1);
        } else if (dst_res != 0) {
            op1.src_res = dst_res;
            enqueue(&op1);
        }

        uint8_t expected_bytes = __buffered_bytes + __int_fetched_bytes - (imm_op1 ? dst_length : 1);

        // enqueue required fetch operations for the second operand
        if (__int_operand_information[opcode].operand_count == 2) {
            if (imm_op2) {
                if (!__int_operand_information[opcode].operand2_immediate && !deref_op2) {
                    __buffered_bytes++;
                    ip -= __buffered_bytes;
                    throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                    return;
                }

                if (expected_bytes < src_length) {
                    ENQUEUE_FETCH(fetch_imm_op2);
                }

                src_res = (src_length == 4) ? RES_FETCH_IMM32 : RES_FETCH_IMM8;
            } else {
                if (expected_bytes == 0) {
                    ENQUEUE_FETCH(fetch_reg_op2);
                }

                src_res = RES_FETCH_REGISTER;
            }
        }

        op2.opcode = MOP_WRITE_REGISTER;
        op2.dst_res = RES_REGISTER;
        op2.dst = &__int_op2;

        if (src_res != 0 && deref_op2) {
            if (!__int_operand_information[opcode].allows_dereferences) {
                __buffered_bytes++;
                ip -= __buffered_bytes;
                throw_interrupt_exception(INT_E_INVALID_OPCODE, 0, ip-1);
                return;
            }

            if (rel) {
                static MicroOperation get_eff_addr;
                get_eff_addr.opcode = MOP_EFF_ADDR;
                get_eff_addr.dst_res = src_res;
                get_eff_addr.src_res = RES_IMMEDIATE;
                get_eff_addr.src.value = ip - __buffered_bytes - 2;
                enqueue(&get_eff_addr);
            } else {
                static MicroOperation set_mar;
                set_mar.opcode = MOP_WRITE_REGISTER;
                set_mar.dst_res = RES_REGISTER;
                set_mar.dst = &memory_addr_register;
                set_mar.src_res = src_res;
                enqueue(&set_mar);
            }

            static MicroOperation memory_read2;
            memory_read2.opcode = MOP_READ_MEMORY;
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

        // place the consumed byte back to the fetch register
        fetch_register >>= 8;
        fetch_register |= ((uint64_t) byte2 << 56);
    }

    switch (opcode) {
        case I_ADD: { // ADD
            static MicroOperation write_result;

            DO_ALU_INVOKE(ALU_ADD, do_add);

            // write the result
            if (deref_op1) {
                DO_MOV_RR(memory_addr_register, __int_dst_addr, set_mar);
                DO_MOV_RR(memory_data_register, __int_alu_result, set_mdr);

                write_result.opcode = MOP_WRITE_MEMORY;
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

        case I_MOV: { // MOV
            static MicroOperation do_mov;

            if (deref_op1) {
                do_mov.opcode = MOP_WRITE_MEMORY;
                DO_MOV_RR(memory_addr_register, __int_dst_addr, set_mar);
                DO_MOV_RR(memory_data_register, __int_op2, set_mdr);
            } else {
                do_mov.opcode = MOP_WRITE_REGISTER;
                do_mov.dst_res = RES_REGISTER;
                do_mov.dst = (uint32_t *) &__int_register_register;
                do_mov.src_res = RES_REGISTER;
                do_mov.src.reg = &__int_op2;
            }

            enqueue(&do_mov);
            return;
        }

        case I_CMP: { // CMP
            /*
                The CMP instruction performs a subtraction between the 2 operands without saving the result
                in order to modify the flags accordingly.
            */

            DO_ALU_INVOKE(ALU_SUB, do_sub);
            return;
        }

        case I_JCC: {
            uint8_t xor = (byte2 & 0b00010000) >> 4;
            uint8_t _fl = (byte2 & 0b00001111);

            DO_MOV_RR(__int_dst_addr, __int_op1, mov_dst_op1);

            DO_MOV_RR(__int_op1, flags, mov_op1_flags);
            DO_MOV_RI(__int_op2, _fl, mov_op2_fl);
            DO_ALU_INVOKE(((xor) ? ALU_XOR : ALU_AND), alu_invoke);

            DO_JZ_R(__int_dst_addr, jz);
            
            // restore flags
            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_OR, or_flags); // op1 and op2 are already set
            DO_MOV_RR(flags, __int_alu_result, mov_flags_res);

            return;
        }

        case I_PUSH: { // PUSH
            DO_MOV_RR(__int_dst_addr, __int_op1, mov_dst_op1);
            DO_PUSH_R(__int_dst_addr, 1);

            return;
        }

        case I_POP: {
            DO_POP(1);

            static MicroOperation mov_reg_mdr;
            mov_reg_mdr.opcode = MOP_WRITE_REGISTER;
            mov_reg_mdr.dst_res = RES_REGISTER;
            mov_reg_mdr.src_res = RES_REGISTER;
            mov_reg_mdr.dst = (uint32_t *) &__int_register_register;
            mov_reg_mdr.src.reg = &memory_data_register;
            enqueue(&mov_reg_mdr);

            return;
        }

        /* CALL */
        /* RET */
        
        case I_JMP: { // JMP
            DO_JUMP_R(__int_op1, do_jmp);

            return;
        }

        case I_LIDT: {
            // TODO: RPL check
            DO_MOV_RR(interrupt_descriptor_table_register, __int_op1, mov_idtr_op1);

            return;
        }

        /* INT */
        
        case I_CLI: { // CLI
            DO_MOV_RR(__int_op1, flags, set_op1);
            DO_MOV_RI(__int_op2, ~FLAGS_IF, set_op2);
            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_AND, and_flags);
            DO_MOV_RR(flags, __int_alu_result, set_flags);

            return;
        }

        case I_STI: { // STI
            DO_MOV_RR(__int_op1, flags, set_op1);
            DO_MOV_RI(__int_op2, FLAGS_IF, set_op2);
            DO_ALU_INVOKE_IGNORE_FLAGS(ALU_OR, or_flags);
            DO_MOV_RR(flags, __int_alu_result, set_flags);

            return;
        }

        case I_SUB: { // SUB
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
        
        case I_IN: { // IN
            static MicroOperation do_in;
            do_in.opcode = MOP_IO_IN;
            do_in.dst_res = RES_REGISTER;
            do_in.dst = (uint32_t *) &__int_register_register;
            enqueue(&do_in);

            return;
        }

        case I_OUT: { // OUT
            static MicroOperation do_out;
            do_out.opcode = MOP_IO_OUT;
            enqueue(&do_out);

            return;
        }

        /* MUL */
        
        case I_IRET: { // IRET
            DO_POP_R(flags, 1);

            DO_POP(2);
            DO_JUMP_R(memory_data_register, jmp_mdr);

            return;
        }

        case I_PUSHA: { // PUSHA
            DO_PUSH_R(registers[REGISTER_A], 1);
            DO_PUSH_R(registers[REGISTER_B], 2);
            DO_PUSH_R(registers[REGISTER_C], 3);
            DO_PUSH_R(registers[REGISTER_D], 4);
            DO_PUSH_R(registers[REGISTER_H], 5);
            DO_PUSH_R(registers[REGISTER_L], 6);

            return;
        }

        case I_POPA: { // POPA
            DO_POP_R(registers[REGISTER_L], 1);
            DO_POP_R(registers[REGISTER_H], 2);
            DO_POP_R(registers[REGISTER_D], 3);
            DO_POP_R(registers[REGISTER_C], 4);
            DO_POP_R(registers[REGISTER_B], 5);
            DO_POP_R(registers[REGISTER_A], 6);

            return;
        }

        case I_OR: { // OR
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

        case I_XOR: { // XOR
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

        case I_AND: { // AND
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

        case 0x1C: {
            __int_exec_completed = true;
            return;
        }

        /* LSH */
        /* RSH */
    }
}