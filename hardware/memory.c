#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>


uint8_t *memory;

uint32_t memory_data_register = 0;
uint32_t memory_addr_register = 0;
bool memory_write = false;


void memory_init(uint32_t size) {
    memory = calloc(1, size);
    return;
}

// #define DEBUG_SHOW_MEM_REQ

extern void dump_registers();
void memory_request() {
    #ifdef DEBUG_SHOW_MEM_REQ
    printf("memory request: MAR = 0x%08x, MDR = 0x%08x\n", memory_addr_register, memory_data_register);
    #endif

    // dump_registers();

    if (memory_write) {
        memory[memory_addr_register+0] = (memory_data_register >> 0x18) & 0xFF;
        memory[memory_addr_register+1] = (memory_data_register >> 0x10) & 0xFF;
        memory[memory_addr_register+2] = (memory_data_register >> 0x08) & 0xFF;
        memory[memory_addr_register+3] = (memory_data_register >> 0x00) & 0xFF;
    } else {
        memory_data_register = (memory[memory_addr_register+0] << 0x18) + \
                               (memory[memory_addr_register+1] << 0x10) + \
                               (memory[memory_addr_register+2] << 0x08) + \
                               (memory[memory_addr_register+3] << 0x00);
    }

    return;
}