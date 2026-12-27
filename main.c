#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <io.h>
#include <int.h>
#include <memory.h>
#include <micro_ops.h>

#include <dev/pic.h>
#include <dev/timer.h>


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
            printf("slice threshold\n");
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

int main() {
    uint8_t instructions[] = {
        (0x19 << 2) | 3, 0x00, 0x00, 0x00, 0x00, 0x10, 0xFF, 0xFE, 0x00, 0x00,  // out PIC_IMR, 0xFFFE0000
        (0x19 << 2) | 3, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03,  // out TIMER_CMD, TIMER_SET_FREQ
        (0x19 << 2) | 3, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01,  // out TIMER_DAT, 1
        (0x19 << 2) | 3, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,  // out TIMER_CMD, TIMER_ENABLE
        (0x15 << 2),                                                            // sti
        (0x03 << 2) | 1, 0x00, 0x09, 0x00, 0x08, 0x00, 0x00,                    // mov cr1, 0x00080000
        (0x1E << 2) | 1, 0x00, 0x08, 0x00, 0x00, 0x00, 0x01,                    // or cr0, CR0_PG_BIT
        0xE0,                                                                   // invalid opcode to trigger int 2 and print cpu state
        (0x11 << 2) | 3, 0x00, 0x00, 0x10, 0x00, 0x38                           // jmp 0x100015
    };

    ip = 0x00100000;
    registers[REGISTER_SP] = BIOS_STACK_ADDR;
    registers[REGISTER_CR0] = CR0_BIT_WP | CR0_BIT_XP | CR0_BIT_SMEP;
    queue_init();

    memory_init(8192);
    memcpy(memory + 0x00100000, instructions, sizeof(instructions));

    // for (int i = ip; i < ip + sizeof(instructions); i++) {
    //     printf("0x%08x: 0x%02x\n", i, memory[i]);
    // }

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

    // mov d, 0xFFFFFFFF
    memory[0x00110200] = 0x0D;
    memory[0x00110201] = 0x00;
    memory[0x00110202] = 0x03;
    memory[0x00110203] = 0xFF;
    memory[0x00110204] = 0xFF;
    memory[0x00110205] = 0xFF;
    memory[0x00110206] = 0xFF;

    // iret
    memory[0x00110207] = 0x1B << 2;

    // end
    memory[0x00110208] = 0x2B << 2;

    io_init();
    register_pic();
    register_timer();

    do {
        cpu_cycle();
    } while (!__int_exec_completed);

    printf("Execution completed!\n=====================================\n");
    dump_registers();

    free(memory);

    return 0;
}