#pragma once

#include <stdint.h>
#include <stdbool.h>

#define DEBUG_SHOW_MOPS         false
#define DEBUG_SHOW_INTS         true
#define DEBUG_SHOW_MEM_REQ      false
#define DEBUG_SHOW_MEM_FETCH    false
#define DEBUG_SHOW_DECODE       false
#define DEBUG_SHOW_JUMPS        false
#define DEBUG_SHOW_ALU_RES      false

#define CLOCK_FREQ          100000ULL
#define CLOCK_CYCLE_NS      (1000000000ULL / CLOCK_FREQ)
#define CYCLES_PER_DEV_CHK  100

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

#define FLAGS_N         0b0000000000000001
#define FLAGS_Z         0b0000000000000010
#define FLAGS_C         0b0000000000000100
#define FLAGS_OF        0b0000000000001000
#define FLAGS_IF        0b0000000000010000
#define FLAGS_CPL       0b0000000011100000

#define CR0_BIT_PG      0b00000001
#define CR0_BIT_WP      0b00000010
#define CR0_BIT_XP      0b00000100
#define CR0_BIT_AC      0b00001000
#define CR0_BIT_SMEP    0b00010000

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

#define INT_E_DIVISION          0x00 // division by zero
#define INT_E_AC                0x01 // alignment check
#define INT_E_INVALID_OPCODE    0x02
#define INT_E_PRIVILEGE         0x03
#define INT_E_PAGE              0x04

#define IRQ_TIMER               0x10

/*
    Fault Status Register for page faults:
    bit 0: present
    bit 1: read
    bit 2: write
    bit 3: fetch
    bit 4: kernel
*/
#define FS_PAGE_PRESENT         0x01
#define FS_PAGE_PERM_READ       0x02
#define FS_PAGE_PERM_WRITE      0x04
#define FS_PAGE_PERM_FETCH      0x08
#define FS_PAGE_KERNEL          0x10


void debug_print(bool condition, const char *__restrict fmt, ...);