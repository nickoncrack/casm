#include <alu.h>

#define SET_N_Z_FLAGS \
    flags |= (__int_alu_result >> 31) & 1; \
    flags |= ((__int_alu_result == 0) << 1) & 0b10; 

#define CLR_N_Z_FLAGS \
    flags &= 0b1111111111111100;

#define CLR_C_OF_FLAGS \
    flags &= 0b1111111111110011;

#define SET_FLAGS_AFTER_BW \
    if (set_flags) { \
        CLR_N_Z_FLAGS; \
        SET_N_Z_FLAGS; \
        CLR_C_OF_FLAGS; \
    } \
    return; 


extern uint32_t __int_op1, __int_op2;
extern uint32_t __int_alu_result;
extern uint16_t flags;


static void __alu_add_sub(bool sub, bool set_flags) {
    /*
        -(uint32_t) sub : sign extend the subtraction bit
            - if sub = 0, -(uint32_t) sub = 0x00000000
            - if sub = 1, -(uint32_t) sub = 0xFFFFFFFF
        
        __int_op2 ^ -(uint32_t) sub + sub : two's complement inversion (invert bits and add 1)
            - if sub = 0, __int_op2 ^ -(uint32_t) sub + sub = __int_op2 ^ 0x00000000 + 0 = __int_op2
            - if sub = 1, __int_op2 ^ -(uint32_t) sub + sub = __int_op2 ^ 0xFFFFFFFF + 1 = ~__int_op2 + 1

        sum = __int_op1 + b
            - if sub = 0, sum = __int_op1 + __int_op2
            - if sub = 1, sum = __int_op1 + ~_int_op2 + 1 = __int_op1 - __int_op2
    */
    uint32_t b = __int_op2 ^ -(uint32_t) sub;
    uint64_t sum = (uint64_t) __int_op1 + b + sub;
    __int_alu_result = (uint32_t) sum;

    if (set_flags) {
        CLR_N_Z_FLAGS;
        CLR_C_OF_FLAGS;
        
        SET_N_Z_FLAGS;
        flags |= ((sum >> 32) & 1) << 2;                                            // Carry flag
        flags |= ((~(__int_op1 ^ b) & (__int_op1 ^ __int_alu_result)) >> 31) << 3; // Overflow flag
    }

    return;
}

void alu_invoke(enum alu_operation op, bool set_flags) {
    switch (op) {
        case ALU_AND: {
            __int_alu_result = __int_op1 & __int_op2;
            SET_FLAGS_AFTER_BW;
        }

        case ALU_OR: {
            __int_alu_result = __int_op1 | __int_op2;
            SET_FLAGS_AFTER_BW;
        }

        case ALU_XOR: {
            __int_alu_result = __int_op1 ^ __int_op2;
            SET_FLAGS_AFTER_BW;
        }

        case ALU_ADD: {
            return __alu_add_sub(false, set_flags);
        }

        case ALU_SUB: {
            return __alu_add_sub(true, set_flags);
        }

        case ALU_LNOT: {
            __int_alu_result = !__int_op1;
            SET_FLAGS_AFTER_BW;
        }

        default: {
            return;
        }
    }
}