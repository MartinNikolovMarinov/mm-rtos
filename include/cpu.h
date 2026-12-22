#pragma once

#include "macro_magic.h"
#include "types.h"

static inline void cpu_delay_cycles(u64 cycles) {
    asm volatile(
        "cbz  %0, 2f\n"
        "1:\n"
        "subs %0, %0, #1\n"
        "b.ne 1b\n"
        "2:\n"
        : "+r"(cycles)
        :
        : "cc", "memory"
    );
}

static inline void cpu_wfe(void) {
    asm volatile("wfe");
}

[[noreturn]] static inline void halt_cpu() {
    while (true) {
        cpu_wfe();
    }

    UNREACHABLE;
}
