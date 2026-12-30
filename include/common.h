#pragma once

#include <stdint.h>
#include <stdbool.h>

/* debug flags */
#define DEBUG_SHOW_MOPS         false
#define DEBUG_SHOW_INTS         true
#define DEBUG_SHOW_MEM_REQ      false
#define DEBUG_SHOW_MEM_FETCH    false
#define DEBUG_SHOW_DECODE       false
#define DEBUG_SHOW_JUMPS        false
#define DEBUG_SHOW_ALU_RES      false

/* clock configuration */
#define CLOCK_FREQ          100000ULL
#define CLOCK_CYCLE_NS      (1000000000ULL / CLOCK_FREQ)
#define CYCLES_PER_DEV_CHK  100

/* register encoding */
#define REGISTER_A      0x00
#define REGISTER_B      0x01
#define REGISTER_C      0x02
#define REGISTER_D      0x03
#define REGISTER_H      0x04
#define REGISTER_L      0x05
#define REGISTER_SP     0x06
#define REGISTER_BP     0x07
#define REGISTER_CR0    0x08
#define REGISTER_CR1    0x09

/* processor state flags */
#define FLAGS_N         0b0000000000000001
#define FLAGS_Z         0b0000000000000010
#define FLAGS_C         0b0000000000000100
#define FLAGS_OF        0b0000000000001000
#define FLAGS_IF        0b0000000000010000
#define FLAGS_CPL       0b0000000011100000

/* control register flags */
#define CR0_BIT_PG      0b00000001
#define CR0_BIT_WP      0b00000010
#define CR0_BIT_XP      0b00000100
#define CR0_BIT_AC      0b00001000
#define CR0_BIT_SMEP    0b00010000

/* instruction opcodes */
#define I_ADD           0x01
#define I_MOV           0x02
#define I_CMP           0x03
#define I_JCC           0x04
#define I_PUSH          0x05
#define I_POP           0x06
#define I_CALL          0x07
#define I_RET           0x08
#define I_JMP           0x09
#define I_LIDT          0x0A
#define I_INT           0x0B
#define I_CLI           0x0C
#define I_STI           0x0D
#define I_SUB           0x0E
#define I_DIV           0x0F
#define I_IN            0x10
#define I_OUT           0x11
#define I_MUL           0x12
#define I_IRET          0x13
#define I_PUSHA         0x14
#define I_POPA          0x15
#define I_OR            0x16
#define I_XOR           0x17
#define I_AND           0x18
#define I_LSH           0x19
#define I_RSH           0x1A
#define I_INVLPG        0x1B

/* fault interrupt vectors */
#define INT_E_DIVISION          0x00 // division by zero
#define INT_E_AC                0x01 // alignment check
#define INT_E_INVALID_OPCODE    0x02
#define INT_E_PRIVILEGE         0x03
#define INT_E_PAGE              0x04

/* interrupt request vectors */
#define IRQ_TIMER               0x10

/* fault status bits */
// v=04
#define FS_PAGE_PRESENT         0x01
#define FS_PAGE_PERM_READ       0x02
#define FS_PAGE_PERM_WRITE      0x04
#define FS_PAGE_PERM_FETCH      0x08
#define FS_PAGE_KERNEL          0x10


#define PAGE_SIZE           0x1000
#define BIOS_BIN_SIZE       (96 * PAGE_SIZE)
#define BIOS_REGION_SIZE    (128 * PAGE_SIZE)
#define BIOS_STACK_SIZE     (8 * PAGE_SIZE)

#define BIOS_START_ADDR     0x1000
#define BIOS_DATA_ADDR      (BIOS_START_ADDR + BIOS_BIN_SIZE)
#define BIOS_END_ADDR       (BIOS_START_ADDR + BIOS_REGION_SIZE - 1)
#define BIOS_HANDOFF_ADDR   0x00010000
#define BIOS_STACK_ADDR     0x00080000

#define INITIAL_PAGE_TABLE_ADDR 0x00080000


void debug_print(bool condition, const char *__restrict fmt, ...);