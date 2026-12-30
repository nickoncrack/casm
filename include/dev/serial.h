#pragma once

#include <dev/devmain.h>

#define SERIAL_BASE     0x20
#define SERIAL_CMD_PORT (SERIAL_BASE + 0)
#define SERIAL_DAT_PORT (SERIAL_BASE + 1)

#define SERIAL_CMD_STATUS   0x01


void register_serial(char *path);