#include <stdio.h>
#include <stdarg.h>

#include <common.h>


void debug_print(bool condition, const char *__restrict fmt, ...) {
    if (condition) {
        va_list args;
        va_start(args, fmt);
        vfprintf(stdout, fmt, args);
        va_end(args);
    }

    return;
}


extern uint32_t registers[8];
extern uint32_t flags;
extern uint32_t sp, bp, ip;
extern uint32_t interrupt_descriptor_table_register;
extern uint32_t interrupt_mask_register, interrupt_status_register;
extern uint32_t fault_addr_register, fault_status_register;
extern uint32_t page_table_register;

void dump_registers() {
    printf(
        "FLAGS=0x%08X IP=0x%08X PTR=0x%08X\n"
        "A=0x%08X B=0x%08X C=0x%08X  D=0x%08X\n"
        "H=0x%08X L=0x%08X SP=0x%08X BP=0x%08X\n"
        "IMR=0x%08X ISR=0x%08X IDTR=0x%08X\n"
        "FSR=0x%02x       FAR=0x%08X\n\n",

        flags, ip, page_table_register,
        registers[0], registers[1], registers[2], registers[3],
        registers[4], registers[5], sp, bp,
        interrupt_mask_register, interrupt_status_register, interrupt_descriptor_table_register,
        fault_status_register, fault_addr_register
    );
}

void dump_registers_int(uint8_t n) {
    printf("    v=%02x ", n);
    dump_registers();
}