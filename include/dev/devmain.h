#pragma once

#include <common.h>

#define DEV_INVALID_CMD     0xFFFFFFFF


enum device_state {
    DEV_STAT_DISABLED,
    DEV_STAT_READY,
    DEV_STAT_FAILED,
    DEV_STAT_BUSY
};


void devices_check_events();
void register_devices();