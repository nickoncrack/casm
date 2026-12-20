#pragma once

#include <stdint.h>


extern uint32_t memory_data_register;
extern uint32_t memory_addr_register;
extern bool memory_write;

void memory_init(uint32_t size);
void memory_request();