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

    // Context switching needs a stopping condition. Set it in timer.c:timer_callback()
    // uint8_t irq0_handler[] = {
    //     (0x1C << 2),                                            // pusha
    //     (0x0D << 2) | 0b00, 0x00, 0x07,                         // push bp
    //     (0x03 << 2) | 0b01, 0x50, 0x00, 0x00, 0x00, 0x20, 0x00, // movd a, [0x2000]
    //     (0x03 << 2) | 0b10, 0x90, 0x00, 0x00, 0x20, 0x00, 0x06, // movd [0x2000], sp
    //     (0x03 << 2) | 0b00, 0x00, 0x06, 0x00,                   // mov sp, a
    //     (0x0E << 2) | 0b00, 0x07,                               // pop bp
    //     (0x1D << 2),                                            // popa
    //     (0x1B << 2)                                             // iret
    // };

    // uint8_t instructions[] = {
    //     (0x0D << 2) | 0b10, 0x00, 0x00, 0x10, 0x01, 0x00,       // push 0x00100100
    //     (0x0D << 2) | 0b10, 0x00, 0x00, 0x00, 0x00, 0x10,       // push 0x00000010
    //     (0x1C << 2),                                            // pusha
    //     (0x0D << 2) | 0b10, 0x00, 0x00, 0x00, 0x00, 0xFF,       // push 0x000000FF
    //     (0x03 << 2) | 0b10, 0x90, 0x00, 0x00, 0x20, 0x00, 0x06, // movd [0x2000], sp
    //     (0x03 << 2) | 0b01, 0x50, 0x01, 0x00, 0x00, 0x20, 0x00, // movd b, [0x2000]
    //     (0x19 << 2) | 0b11, 0x10, 0xFF, 0xFE, 0x00, 0x00,       // out PIC_IMR, 0xFFFE0000
    //     (0x19 << 2) | 0b11, 0x01, 0x00, 0x00, 0x00, 0x03,       // out TIMER_CMD, TIMER_SET_FREQ
    //     (0x19 << 2) | 0b11, 0x02, 0x00, 0x00, 0x00, 0x64,       // out TIMER_DAT, 100
    //     (0x19 << 2) | 0b11, 0x01, 0x00, 0x00, 0x00, 0x01,       // out TIMER_CMD, TIMER_ENABLE
    //     (0x03 << 2) | 0b01, 0x00, 0x09, 0x00, 0x08, 0x00, 0x00, // mov cr1, 0x00080000
    //     (0x1E << 2) | 0b01, 0x08, 0x00, 0x00, 0x00, 0x01,       // or cr0, CR0_PG_BIT
    //     (0x15 << 2),                                            // sti
    //     (0x02 << 2) | 0b01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, // add a, 1
    //     (0x02 << 2) | 0b01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, // add b, 2
    //     (0x11 << 2) | 0b11, 0x00, 0x10, 0x00, 0x47              // jmp 0x10005A
    // };

    // // 0x00100100
    // uint8_t program2[] = {
    //     (0x02 << 2) | 0b01, 0x00, 0x04, 0x00, 0x00, 0x00, 0x01, // add h, 1
    //     (0x02 << 2) | 0b01, 0x00, 0x05, 0x00, 0x00, 0x00, 0x02, // add l, 2
    //     (0x11 << 2) | 0b11, 0x00, 0x10, 0x01, 0x00              // jmp 0x00100100
    // };

    uint8_t instructions[] = {
        (I_MOV << 3) | 0b01, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,    // mov a, 0xFFFFFFFF
        (I_ADD << 3) | 0b01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,    // add a, 1
        (I_JCC << 3) | 0b10, 0x18, 0x00, 0x10, 0x01, 0x00,          // jnv 0x00100100
        (I_JMP << 3) | 0b10, 0x00, 0x11, 0x02, 0x08                 // jmp 0x00110208
    };

    uint8_t program2[] = {
        (I_MOV << 3) | 0b01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,    // mov b, 1
        (0x1C << 3)
    };

    uint8_t irq0_handler[] = {
        (I_MOV << 3) | 0b01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02,    // mov b, 2
        (0x1C << 3)
    };

    ip = 0x00100000;
    registers[REGISTER_SP] = BIOS_STACK_ADDR;
    registers[REGISTER_CR0] = CR0_BIT_WP | CR0_BIT_XP | CR0_BIT_SMEP;
    queue_init();

    memory_init(8192);
    memcpy(memory + 0x00100000, instructions, sizeof(instructions));
    memcpy(memory + 0x00100100, program2, sizeof(program2));
    memcpy(memory + 0x00110208, irq0_handler, sizeof(irq0_handler));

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