#include <stdio.h>

#include <io.h>
#include <dev/serial.h>


static enum device_state __serial_state = DEV_STAT_READY;
static uint8_t __dev_waiting_cmd = 0;
static FILE *__serial_fp = NULL;


static void __serial_read(uint8_t off, uint32_t *data) {
    switch (__dev_waiting_cmd) {
        case SERIAL_CMD_STATUS: {
            *data = (uint32_t) __serial_state;
            break;
        }
    }

    __dev_waiting_cmd = 0;

    return;
}

static void __serial_write(uint8_t off, uint32_t data) {
    if (off == 0) { // SERIAL_CMD
        switch (data) {
            case SERIAL_CMD_STATUS: {
                __dev_waiting_cmd = SERIAL_CMD_STATUS;
                return;
            }

            default :{
                return;
            }
        }
    }

    // SERIAL_DAT
    __serial_state = DEV_STAT_BUSY;
    fputc(data, __serial_fp);
    __serial_state = DEV_STAT_READY;

    return;
}

void register_serial(char *path) {
    static IOEntry serial;
    serial.base = SERIAL_BASE;
    serial.read = &__serial_read;
    serial.write = &__serial_write;

    if (path != NULL) {
        __serial_fp = fopen(path, "w+");
    } else {
        __serial_fp = stdout;
    }

    return io_attach(&serial, 2);
}