#pragma once

#include "macro_magic.h"
#include "types.h"

// NOTE: Instructions specific to the AArch64 Armv8-A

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

typedef enum CPU_EXCEPTION_LEVEL : u32 {
    CPU_EXCEPTION_LEVEL_EL0 = 0,
    CPU_EXCEPTION_LEVEL_EL1 = 1,
    CPU_EXCEPTION_LEVEL_EL2 = 2,
    CPU_EXCEPTION_LEVEL_EL3 = 3
} CPU_EXCEPTION_LEVEL;

/**
 * \brief Reads the special-purpose system register that holds the current Exception Level (CurrentEL).
 *
 * @returns The exception level -
 *   * 0 - EL0 Application
 *   * 1 - EL1 Rich OS
 *   * 2 - EL2 Hypervisor
 *   * 3 - EL3 Firmware
 */
static inline CPU_EXCEPTION_LEVEL cpu_get_el(void) {
    u64 el;
    asm volatile("mrs %0, CurrentEL" : "=r"(el));
    return (CPU_EXCEPTION_LEVEL)((el >> 2) & 0x3);
}
