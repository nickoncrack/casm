#pragma once

#include <stdint.h>

#define TLB_ENTRY_NO    1024

#define PAGE_PERM_R     0b001
#define PAGE_PERM_W     0b010
#define PAGE_PERM_X     0b100


typedef struct {
    uint32_t physical_addr;

    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint8_t reserved : 3;
    uint8_t perms: 3;
    uint8_t kernel : 1;
    uint8_t present: 1;
    #else
    uint8_t present : 1;
    uint8_t kernel : 1;
    uint8_t perms : 3;
    uint8_t reserved : 3;
    #endif
} __attribute__((packed)) page_t;


extern uint32_t memory_data_register;
extern uint32_t memory_addr_register;
extern bool memory_write;

void memory_init(uint32_t size);
void memory_request();