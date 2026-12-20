#pragma once

#include <common-rewrite.h>

// interrputs 0-16 are hardware exceptions, therefore unmaskable
#define NON_MASKABLE_INTERRUPTS 0xFFFF


void service_interrupts();
void set_interrupt_pending(uint8_t n);