#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tools/args.h"

#include <io.h>
#include <int.h>
#include <memory.h>
#include <micro_ops.h>

#include <dev/pic.h>
#include <dev/timer.h>
#include <dev/serial.h>


bool __int_exec_completed = false;

uint32_t ip, flags;
uint32_t registers[10] = { 0 };

extern uint8_t *memory;
extern uint8_t __crt_mop_cycle_cost;

extern void dump_registers();
extern void enqueue_next_instruction();
extern void cpu_cycle_wait(uint32_t cycles);;


extern void timer_callback(uint32_t slice);

uint32_t slice = 0;
void cpu_cycle() {
    if (queue_empty()) {
        if (slice >= CYCLES_PER_DEV_CHK) {
            timer_callback(slice);
            slice = 0;
        }

        // check interrupts !!!
        service_interrupts();

        if (queue_empty()) {
            enqueue_next_instruction();
        }
    }

    MicroOperation *op = dequeue();
    exec_micro_op(op);

    cpu_cycle_wait(__crt_mop_cycle_cost);
    slice += __crt_mop_cycle_cost;
}


int main(int argc, char *argv[]) {
    // CommandLineArgs *args = parse_args(argc, argv);

    uint8_t instructions[] = {
        (I_MOV << 3) | 0b001, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0A,    // mov a, 10
        (I_CMP << 3) | 0b001, 0x00, 0x00, 0x00, 0x00, 0x0A,          // cmp a, 9
        (I_JCC << 3) | 0b010, 0b00010011, 0xFF, 0xFF, 0xFF, 0xFF,    // jg 0xFFFFFFFF
        (0x1C << 3)
    };

    ip = 0x00100000;
    registers[REGISTER_SP] = BIOS_STACK_ADDR;
    registers[REGISTER_CR0] = CR0_BIT_WP | CR0_BIT_XP | CR0_BIT_SMEP;
    queue_init();

    memory_init(8192);
    memcpy(memory + 0x00100000, instructions, sizeof(instructions));
    // memcpy(memory + 0x00100100, program2, sizeof(program2));
    // memcpy(memory + 0x00110208, irq0_handler, sizeof(irq0_handler));

    for (int i = ip; i < ip + sizeof(instructions); i++) printf("0x%08x: %02x\n", i, memory[i]);

    // INT 2 handler address = 0x00110200
    memory[0x00110008] = 0x00;
    memory[0x00110009] = 0x11;
    memory[0x0011000A] = 0x02;
    memory[0x0011000B] = 0x00;

    // INT 10 handler address = 0x00110208
    memory[0x00110040] = 0x00;
    memory[0x00110041] = 0x11;
    memory[0x00110042] = 0x02;
    memory[0x00110043] = 0x08;

    // INT 2 handler
    memory[0x00110200] = 0x2B << 2; // end

    io_init();
    register_pic();
    register_timer();
    register_serial(NULL);

    do {
        cpu_cycle();
    } while (!__int_exec_completed);

    printf("Execution completed!\n=====================================\n");
    dump_registers();

    free(memory);

    return 0;
}