#include <io.h>
#include <int.h>
#include <dev/timer.h>


static uint32_t __timer_freq = 0;
static uint32_t __timer_tick_count = 0;
static uint32_t __timer_overflow_cnt = 0;

static uint8_t __dev_waiting_cmd = 0;
static bool __dev_cmd_writable = false;
static enum device_state __timer_state = DEV_STAT_DISABLED;


static void __timer_read(uint8_t off, uint32_t *data) {
    // Reading TIMER_CMD returns the pending command
    if (off == TIMER_CMD_PORT - TIMER_BASE) {
        *data = __dev_waiting_cmd;
        return;
    }

    // TIMER_DAT
    switch (__dev_waiting_cmd) {
        case TIMER_CMD_GET_CNT: {
            *data = __timer_tick_count;
            break;
        }

        case TIMER_CMD_GET_OF: {
            *data = __timer_overflow_cnt;
            break;
        }

        case TIMER_CMD_STATUS: {
            *data = (uint32_t) __timer_state;
            break;
        }

        // invalid command
        default: {
            *data = DEV_INVALID_CMD;
            break;
        }
    }

    __dev_waiting_cmd = 0;
    __dev_cmd_writable = false;
}

static void __timer_write(uint8_t off, uint32_t data) {
    if (off == 0) { // TIMER_CMD
        switch (data) {
            case TIMER_CMD_ENABLE: {
                __timer_state = DEV_STAT_ENABLED;
                return;
            }

            case TIMER_CMD_DISABLE: {
                __timer_state = DEV_STAT_DISABLED;
                return;
            }

            case TIMER_CMD_RESET: {
                __timer_tick_count = 0;
                __timer_overflow_cnt = 0;
                __dev_waiting_cmd = 0;
                __dev_cmd_writable = false;
                __timer_state = DEV_STAT_DISABLED;
                return;
            }

            default: {
                __dev_waiting_cmd = data;
                __dev_cmd_writable = data == TIMER_CMD_SET_FREQ;
                return;
            }
        }
    }

    // TIMER_DAT
    if (!__dev_cmd_writable) {
        // discard the data
        return;
    }

    switch (__dev_waiting_cmd) {
        case TIMER_CMD_SET_FREQ: {
            if (data != 0) {
                __timer_freq = data;
                __dev_waiting_cmd = 0;
                __dev_cmd_writable = false;

                return;
            }
        }
    }
}

// ???
void timer_callback(uint32_t cycles) {
    if (__timer_state == DEV_STAT_ENABLED) {
        set_interrupt_pending(TIMER_IRQ);

        // not implemented with microcode; runs inside the device
        __timer_tick_count++;
        __timer_overflow_cnt += __timer_tick_count == 0;
    }
}

void register_timer() {
    static IOEntry timer;
    timer.base = TIMER_BASE;
    timer.read = &__timer_read;
    timer.write = &__timer_write;

    return io_attach(&timer, 2);
}