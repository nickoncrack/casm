#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include <int.h>
#include <memory.h>


uint8_t *memory;

static uint32_t tlb_vp[TLB_ENTRY_NO];
static page_t tlb_pp[TLB_ENTRY_NO];

uint32_t page_table_register = INITIAL_PAGE_TABLE_ADDR;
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
    page_t *ptr = (page_t *) (memory + page_table_register + page_idx * sizeof(page_t));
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

    page_t page = get_page(memory_addr_register);
    if (page.perms ^ PAGE_PERM_X) {
        throw_interrupt_exception(INT_E_PAGE, FS_PAGE_PERM_FETCH, memory_addr_register);
        return;
    }

    uint32_t addr = page.physical_addr | (memory_addr_register & 0xFFF);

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

    page_t page = get_page(memory_addr_register);
    if ((page.perms & (1 << memory_write)) ^ (PAGE_PERM_R << memory_write)) {
        throw_interrupt_exception(
            INT_E_PAGE,
            (memory_write) ? FS_PAGE_PERM_WRITE : FS_PAGE_PERM_READ,
            memory_addr_register
        );
        return;
    }

    uint32_t addr = page.physical_addr | (memory_addr_register & 0xFFF);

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
    // TODO: page table init with microcode

    memory = calloc(PAGE_SIZE, n_pages);

    // identity map the first 1 MiB with RWX
    page_t page;
    page.present = 1;
    page.kernel = 1;
    page.perms = PAGE_PERM_R | PAGE_PERM_W | PAGE_PERM_X;

    // skip the page at 0x00000000
    for (int i = 1; i < 8192; i++) {
        page.physical_addr = i * PAGE_SIZE;
        memcpy(memory + page_table_register + i * sizeof(page_t), &page, sizeof(page_t));
    }
    return;
}