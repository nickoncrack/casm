#pragma once

#include <stdint.h>
#include <stdbool.h>


enum alu_operation {
    ALU_AND,
    ALU_OR,
    ALU_XOR,
    ALU_SHL,
    ALU_SHR,
    ALU_ADD,
    ALU_SUB,
    ALU_LNOT
};

void alu_invoke(enum alu_operation op, bool set_flags);