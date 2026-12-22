#pragma once

#include <stdint.h>
#include <stdbool.h>

#define DEBUG_SHOW_MOPS     false
#define DEBUG_SHOW_INTS     true
#define DEBUG_SHOW_MEM_REQ  false


#define REGISTER_A      0x00
#define REGISTER_B      0x01
#define REGISTER_C      0x02
#define REGISTER_D      0x03
#define REGISTER_H      0x04
#define REGISTER_L      0x05
#define REGISTER_SP     0x06
#define REGISTER_BP     0x07

#define PAGE_SIZE           0x1000
#define BIOS_BIN_SIZE       (96 * PAGE_SIZE)
#define BIOS_REGION_SIZE    (128 * PAGE_SIZE)
#define BIOS_STACK_SIZE     (8 * PAGE_SIZE)

#define BIOS_START_ADDR     0x1000
#define BIOS_DATA_ADDR      (BIOS_START_ADDR + BIOS_BIN_SIZE)
#define BIOS_END_ADDR       (BIOS_START_ADDR + BIOS_REGION_SIZE - 1)
#define BIOS_HANDOFF_ADDR   0x00010000
#define BIOS_STACK_ADDR     0x00080000

#define INT_E_DIVISION          0x00 // division by zero
#define INT_E_NMI               0x01 // non maskable interrupt
#define INT_E_INVALID_OPCODE    0x02
#define INT_E_PRIVILEGE         0x03
#define INT_E_PAGE              0x04
#define INT_E_NO_DEVICE         0x05

#define IRQ_TIMER               0x20


void debug_print(bool condition, const char *__restrict fmt, ...);