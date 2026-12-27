#include <io.h>
#include <stdlib.h>
#include <string.h>

#include <stdio.h>


static IOEntry *io_table;


void io_attach(IOEntry *handler, uint8_t count) {
    for (int i = 0; i < count; i++) {
        memcpy(&io_table[handler->base + i], handler, sizeof(IOEntry));
    }

    return;
}

void io_read(uint8_t port, uint32_t *data) {
    IOEntry e = io_table[port];
    e.read(port - e.base, data);
}

void io_write(uint8_t port, uint32_t data) {
    IOEntry e = io_table[port];
    e.write(port - e.base, data);
}

void io_init() {
    io_table = calloc(256, sizeof(IOEntry));
    return;
}