#pragma once

#include <common.h>


typedef struct {
    void (*read)(uint8_t off, uint32_t *data);
    void (*write)(uint8_t off, uint32_t data);
    
    uint8_t base;
} IOEntry;

void io_attach(IOEntry *handler, uint8_t count);
void io_read(uint8_t port, uint32_t *data);
void io_write(uint8_t port, uint32_t data);

void io_init();