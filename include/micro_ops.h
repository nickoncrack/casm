#pragma once

#include <stdint.h>
#include <stdbool.h>

#define DO_ALU_INVOKE(operator, op) \
    static MicroOperation op; \
    op.opcode = MOP_ALU_INVOKE + operator; \
    enqueue(&op);

#define DO_ALU_INVOKE_IGNORE_FLAGS(operator, op) \
    static MicroOperation op; \
    op.opcode = MOP_ALU_INVOKE + (uint8_t) (~operator & 0xFF); \
    enqueue(&op);

#define DO_MOV_RR(reg1, reg2, op) \
    static MicroOperation op; \
    op.opcode = MOP_WRITE_REGISTER; \
    op.dst_res = RES_REGISTER; \
    op.src_res = RES_REGISTER; \
    op.dst = &reg1; \
    op.src.reg = &reg2; \
    enqueue(&op);

#define DO_MOV_RI(reg, imm, op) \
    static MicroOperation op; \
    op.opcode = MOP_WRITE_REGISTER; \
    op.dst_res = RES_REGISTER; \
    op.src_res = RES_IMMEDIATE; \
    op.dst = &reg; \
    op.src.value = imm; \
    enqueue(&op);

#define DO_MEM_R(op) \
    static MicroOperation op; \
    op.opcode = MOP_READ_MEMORY; \
    enqueue(&op);

#define DO_MEM_W(op) \
    static MicroOperation op; \
    op.opcode = MOP_WRITE_MEMORY; \
    enqueue(&op);

#define DO_JUMP_R(reg, op) \
    static MicroOperation op; \
    op.opcode = MOP_JUMP; \
    op.dst_res = RES_REGISTER; \
    op.dst = &reg; \
    enqueue(&op);

#define DO_JZ_R(r, val, op) \
    static MicroOperation op; \
    op.opcode = MOP_JUMP_IF_Z; \
    op.dst_res = RES_REGISTER; \
    op.src_res = RES_REGISTER; \
    op.dst = &r; \
    op.src.reg = &val; \
    enqueue(&op);

#define DO_PUSH_R(reg, n) \
    DO_MOV_RR(__int_op1, registers[REGISTER_SP], mov_op1_sp_##n); \
    DO_MOV_RI(__int_op2, 4, mov_op2_4_##n); \
    DO_ALU_INVOKE_IGNORE_FLAGS(ALU_SUB, dec_sp_##n); \
    DO_MOV_RR(registers[REGISTER_SP], __int_alu_result, mov_sp_alu_##n); \
    DO_MOV_RR(memory_addr_register, registers[REGISTER_SP], mov_mar_sp_##n); \
    DO_MOV_RR(memory_data_register, reg, mov_mdr_ip_##n); \
    DO_MEM_W(push_##n);

#define DO_POP(n) \
    DO_MOV_RR(memory_addr_register, registers[REGISTER_SP], mov_mar_sp_##n); \
    DO_MEM_R(pop_##n); \
    DO_MOV_RR(__int_op1, registers[REGISTER_SP], mov_op1_sp_##n); \
    DO_MOV_RI(__int_op2, 4, mov_op2_4_##n); \
    DO_ALU_INVOKE_IGNORE_FLAGS(ALU_ADD, inc_sp_##n); \
    DO_MOV_RR(registers[REGISTER_SP], __int_alu_result, mov_sp_alu_##n);

#define DO_POP_R(reg, n) \
    DO_POP(n); \
    DO_MOV_RR(reg, memory_data_register, mov_reg_mdr_##n);
    

enum micro_opcode {
    MOP_FETCH,
    MOP_DECODE,
    MOP_READ_MEMORY,
    MOP_WRITE_MEMORY,
    MOP_WRITE_REGISTER,
    MOP_JUMP,
    MOP_JUMP_IF_Z,
    MOP_EFF_ADDR,
    MOP_IO_IN,
    MOP_IO_OUT,
    MOP_ALU_INVOKE,
};

enum op_resolve_type {
    RES_REGISTER=1,
    RES_IMMEDIATE,
    RES_FETCH_REGISTER,
    RES_FETCH_REGISTER_DST,
    RES_FETCH_IMM8, // displacement
    RES_FETCH_IMM32
};


typedef struct {
    enum micro_opcode opcode;
    enum op_resolve_type dst_res;
    enum op_resolve_type src_res;

    uint32_t *dst;
    
    union {
        uint32_t *reg;
        uint32_t value;
    } src;
} MicroOperation;


extern uint32_t __int_op1, __int_op2;
extern uint32_t __int_alu_result;


void queue_init();
bool queue_empty();
void queue_clear();

void enqueue(MicroOperation *op);
MicroOperation *dequeue();

void exec_micro_op(MicroOperation *op);