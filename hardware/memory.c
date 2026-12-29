#include <stdlib.h>
#include <string.h>

#include <int.h>
#include <memory.h>


uint8_t *memory;

static uint32_t tlb_vp[TLB_ENTRY_NO];
static page_t tlb_pp[TLB_ENTRY_NO];

extern uint32_t registers[10];

uint32_t memory_data_register = 0;
uint32_t memory_addr_register = 0;
bool memory_write = false;


// TODO: rewrite with microcode
static page_t get_page(uint32_t va) {
    uint32_t vp = va & 0xFFFFF000;
    uint32_t idx = (vp >> 12) & 0x3FF;

    // TLB hit
    if (tlb_vp[idx] == vp && tlb_pp[idx].present) {
        return tlb_pp[idx];
    }

    // TLB miss
    uint32_t page_idx = va / PAGE_SIZE;
    page_t *ptr = (page_t *) (memory + registers[REGISTER_CR1] + page_idx * sizeof(page_t));
    page_t page = *ptr;

    // page.physical_addr = __builtin_bswap32(page.physical_addr);

    if (!page.present) {
        throw_interrupt_exception(INT_E_PAGE, 0, memory_addr_register);
        page.physical_addr = 0;

        return page;
    }

    tlb_vp[idx] = vp;
    tlb_pp[idx] = page;

    return page;
}

uint32_t get_pa(uint32_t va, uint8_t operation) {
    if (registers[REGISTER_CR0] ^ CR0_BIT_PG) {
        return va;
    }

    page_t page = get_page(va);

    /*
        If protection for the respective operation is not enforced, do not check
        whether the page has the respective permission
    */
    if (
        !(operation == PAGE_PERM_W && registers[REGISTER_CR0] ^ CR0_BIT_WP) && \
        !(operation == PAGE_PERM_X && registers[REGISTER_CR0] ^ CR0_BIT_XP)
    ) {
        if (page.perms ^ operation) {
            throw_interrupt_exception(
                INT_E_PAGE,
                FS_PAGE_PERM_READ - 1 + operation,
                va
            );

            return 0;
        }
    }

    // TODO: alignment check
    return page.physical_addr | (va & 0xFFF);
}


/*
    memory_fetch() is a different operation than memory_request() with memory_write = false.
    Fetching reads executable memory. If a page does not have execute permissions then it
    will not be fetched.
*/
void memory_fetch() {
    debug_print(
        DEBUG_SHOW_MEM_REQ,
        "memory fetch: MAR = 0x%08x\n", memory_addr_register
    );

    uint32_t addr = get_pa(memory_addr_register, PAGE_PERM_X);

    memory_data_register = (memory[addr+0] << 0x18) + \
                           (memory[addr+1] << 0x10) + \
                           (memory[addr+2] << 0x08) + \
                           (memory[addr+3] << 0x00);

    return;
}

void memory_request() {
    debug_print(
        DEBUG_SHOW_MEM_REQ,
        "memory request: MAR = 0x%08x, MDR = 0x%08x\n",
        memory_addr_register, memory_data_register
    );

    uint32_t addr = get_pa(
        memory_addr_register,
        (memory_write) ? PAGE_PERM_W : PAGE_PERM_R
    );

    if (memory_write) {
        memory[addr+0] = (memory_data_register >> 0x18) & 0xFF;
        memory[addr+1] = (memory_data_register >> 0x10) & 0xFF;
        memory[addr+2] = (memory_data_register >> 0x08) & 0xFF;
        memory[addr+3] = (memory_data_register >> 0x00) & 0xFF;
    } else {
        memory_data_register = (memory[addr+0] << 0x18) + \
                               (memory[addr+1] << 0x10) + \
                               (memory[addr+2] << 0x08) + \
                               (memory[addr+3] << 0x00);
    }

    return;
}

void memory_init(uint32_t n_pages) {
    memory = calloc(PAGE_SIZE, n_pages);

    // this is setup is temporary for testing. it will be removed on a real release
    // identity map the first 1 MiB with RWX
    page_t page;
    page.present = 1;
    page.kernel = 1;
    page.perms = PAGE_PERM_R | PAGE_PERM_W | PAGE_PERM_X;

    // skip the page at 0x00000000
    for (int i = 1; i < 8192; i++) {
        page.physical_addr = i * PAGE_SIZE;
        if (page.physical_addr == BIOS_STACK_ADDR) continue;

        memcpy(memory + INITIAL_PAGE_TABLE_ADDR + i * sizeof(page_t), &page, sizeof(page_t));
    }
    return;
}