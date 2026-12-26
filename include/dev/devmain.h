#pragma once

#include <common.h>

#define DEV_INVALID_CMD     0xFFFFFFFF


enum device_state {
    DEV_STAT_DISABLED,
    DEV_STAT_ENABLED,
    DEV_STAT_FAILED
};


void devices_check_events();
void register_devices();