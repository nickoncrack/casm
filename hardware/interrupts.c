#include <int.h>
#include <alu.h>
#include <memory.h>
#include <micro_ops.h>


extern uint32_t registers[8];
extern uint32_t ip, flags;

uint32_t interrupt_mask_register = ~NON_MASKABLE_INTERRUPTS;
uint32_t interrupt_status_register = 0;
uint32_t interrupt_descriptor_table_register = 0x00110000;

uint32_t fault_status_register = 0;
uint32_t fault_addr_register = 0;


extern void enqueue(MicroOperation *op);
extern void dump_registers_int(uint8_t n);

static void __int_service_interrupt(uint8_t n) {
    #if DEBUG_SHOW_INTS
    dump_registers_int(n);
    #endif

    // push ip and flags
    DO_PUSH_R(ip, 1);
    DO_PUSH_R(flags, 2);

    // locate idt entry
    DO_MOV_RI(__int_op2, n << 2, mov_op2_n);
    DO_MOV_RR(__int_op1, interrupt_descriptor_table_register, mov_op1_idtr);

    DO_ALU_INVOKE_IGNORE_FLAGS(ALU_ADD, do_add);

    DO_MOV_RR(memory_addr_register, __int_alu_result, mov_mar_alu);
    DO_MEM_R(read_jmp_addr);

    // jump to the handler address
    DO_JUMP_R(memory_data_register, jmp);

    return;
}

void service_interrupts() {
    /*
        An interrupt is serviced if and only if its set in the interrupt bitmap
        and is unset in the interrupt mask:
        B | M | S
        0 | 0 | 0
        0 | 1 | 0
        1 | 0 | 1
        1 | 1 | 0

        which is equivalent to a & ~b
    */

    uint32_t temp_interrupt_bitmap = interrupt_status_register;
    uint32_t pending;

    while ((pending = temp_interrupt_bitmap & ~interrupt_mask_register) != 0) {
        uint32_t tzc = __builtin_ctz(pending);

        // no pending exceptions and interrupts are disabled
        if (tzc >= 0x10 && (flags ^ FLAGS_IF)) {
            break;
        }

        uint32_t bit = 1U << tzc;
        interrupt_status_register &= ~bit;
        temp_interrupt_bitmap &= ~bit;
        __int_service_interrupt(tzc);
    }

    // uint32_t temp_interrupt_bitmap = interrupt_status_register;

    // while ((temp_interrupt_bitmap & ~interrupt_mask_register) != 0) {
    //     // pending interrupts found, service them in descending priority (ascending interrupt number)
    //     uint32_t tzc = __builtin_ctz(temp_interrupt_bitmap); // trailing zero count

    //     bool is_interrupt_set = (temp_interrupt_bitmap >> tzc) & 1;
    //     bool is_interrupt_masked = (interrupt_mask_register >> tzc) & 1;

    //     if (tzc < 0x10 || flags & FLAGS_IF) {
    //         // if current interrupt is set and is unmasked, service it
    //         if (is_interrupt_set && !is_interrupt_masked) {
    //             interrupt_status_register ^= (1 << tzc); // clear interrupt
    //             temp_interrupt_bitmap ^= (1 << tzc);
    //             __int_service_interrupt(tzc);
    //         } else {
    //             // the interrupt is masked, clear it on the temp bitmap
    //             temp_interrupt_bitmap ^= (1 << tzc);
    //         }
    //     }
    // }

    return;
}

void set_interrupt_pending(uint8_t n) {
    DO_MOV_RR(__int_op1, interrupt_status_register, mov_op1_isr);
    DO_MOV_RI(__int_op2, 1 << n, mov_op2_n);
    DO_ALU_INVOKE_IGNORE_FLAGS(ALU_OR, do_isr_or);
    DO_MOV_RR(interrupt_status_register, __int_alu_result, mov_isr_alu);

    return;
}

/*
    An interrupt exception might be thrown in the middle of an instruction's
    execution, and the execution would have to stop immediately (i.e. page fault, protection fault)
    therefore, throwing interrupt exceptions must clear the instruction queue
*/
extern void queue_clear();
void throw_interrupt_exception(uint8_t n, uint8_t fsr, uint32_t far) {
    queue_clear();

    DO_MOV_RI(fault_status_register, fsr, mov_fsr);
    DO_MOV_RI(fault_addr_register, far, mov_far);

    set_interrupt_pending(n);
}