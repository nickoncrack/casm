#pragma once

#include <dev/devmain.h>

#define TIMER_IRQ       0x10
#define TIMER_BASE      0x01
#define TIMER_CMD_PORT  (TIMER_BASE + 0)
#define TIMER_DAT_PORT  (TIMER_BASE + 1)

#define TIMER_CMD_ENABLE    0x01
#define TIMER_CMD_DISABLE   0x02
#define TIMER_CMD_SET_FREQ  0x03
#define TIMER_CMD_RESET     0x04
#define TIMER_CMD_GET_CNT   0x05
#define TIMER_CMD_GET_OF    0x06
#define TIMER_CMD_STATUS    0x07


void timer_tick();
void register_timer();