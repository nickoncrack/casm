#pragma once

#include <common.h>

// interrputs 0-16 are hardware exceptions, therefore unmaskable
#define NON_MASKABLE_INTERRUPTS 0xFFFF


void service_interrupts();
void set_interrupt_pending(uint8_t n);
void throw_interrupt_exception(uint8_t n, uint8_t fsr, uint32_t far);