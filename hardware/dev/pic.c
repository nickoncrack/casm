#include <io.h>
#include <dev/pic.h>


extern uint32_t interrupt_mask_register;

static void __pic_read(uint8_t off, uint32_t *data) {
    *data = interrupt_mask_register;
}

static void __pic_write(uint8_t off, uint32_t data) {
    interrupt_mask_register = data;
}

void register_pic() {
    static IOEntry e;
    e.base = PIC_IMR;
    e.read = &__pic_read;
    e.write = &__pic_write;

    io_attach(&e, 1);
}