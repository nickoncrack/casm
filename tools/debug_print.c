#include <stdio.h>
#include <stdarg.h>

#include <common.h>


void debug_print(bool condition, const char *__restrict fmt, ...) {
    if (condition) {
        va_list args;
        va_start(args, fmt);
        vfprintf(stdout, fmt, args);
        va_end(args);
    }

    return;
}