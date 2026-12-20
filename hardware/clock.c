#include <time.h>
#include <stdint.h>

#define CLOCK_FREQ      200ULL
#define CLOCK_CYCLE_NS  (1000000000ULL / CLOCK_FREQ)


static uint64_t next_cycle;

static inline uint64_t get_time_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t) ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

void clock_init() {
    next_cycle = get_time_ns();
}

void cpu_cycle_wait(uint32_t cycles) {
    if (!cycles) return;

    next_cycle += CLOCK_CYCLE_NS * cycles;
    while (get_time_ns() < next_cycle);
}
