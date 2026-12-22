#pragma once

#include "types.h"

#define GPIO_OFFSET 0x00200000UL
#define GPIO_BASE (PERIPHERALS_BASE + GPIO_OFFSET)

#define GPIO_GPFSEL0_OFFSET 0x00
#define GPIO_GPFSEL1_OFFSET 0x04
#define GPIO_GPFSEL2_OFFSET 0x08
#define GPIO_GPFSEL3_OFFSET 0x0C
#define GPIO_GPFSEL4_OFFSET 0x10
#define GPIO_GPFSEL5_OFFSET 0x14

// GPFSELn - GPIO Function Select Registers - RW
//
// The GPIO Function Select registers determine the operating mode of each GPIO pin. A pin can be configured as a
// general-purpose input, a general-purpose output, or assigned to an alternate hardware function such as UART, SPI or
// I²C.
//
// The BCM2837B0 has 54 GPIO pins, controlled through six 32-bit function select registers.
// Each GPIO pin requires three bits to encode its function. Therefore, a single 32-bit register can configure up to 10
// GPIO pins:
//
// Register   Offset  Physical address    GPIO pins
// GPFSEL0    0x00    0x3F200000          0–9
// GPFSEL1    0x04    0x3F200004          10–19
// GPFSEL2    0x08    0x3F200008          20–29
// GPFSEL3    0x0C    0x3F20000C          30–39
// GPFSEL4    0x10    0x3F200010          40–49
// GPFSEL5    0x14    0x3F200014          50–53
//
// For example, GPFSEL0:
// Bits    Field     GPIO pin
// 31–30   Reserved  —
// 29–27   FSEL9     9
// 26–24   FSEL8     8
// 23–21   FSEL7     7
// 20–18   FSEL6     6
// 17–15   FSEL5     5
// 14–12   FSEL4     4
// 11–9    FSEL3     3
// 8–6     FSEL2     2
// 5–3     FSEL1     1
// 2–0     FSEL0     0
//
// Function encoding
// Each three-bit field accepts eight possible values:
// Binary     Function
// 000        GPIO input
// 001        GPIO output
// 100        Alternate function 0
// 101        Alternate function 1
// 110        Alternate function 2
// 111        Alternate function 3
// 011        Alternate function 4
// 010        Alternate function 5
//
// NOTE: The meaning of each alternate function depends on the specific GPIO pin and it's described in the manual in
// section 6.2 Alternative Function Assignments page 102.
#define GPIO_GPFSEL0 MMIO32(GPIO_BASE + GPIO_GPFSEL0_OFFSET)
#define GPIO_GPFSEL1 MMIO32(GPIO_BASE + GPIO_GPFSEL1_OFFSET)
#define GPIO_GPFSEL2 MMIO32(GPIO_BASE + GPIO_GPFSEL2_OFFSET)
#define GPIO_GPFSEL3 MMIO32(GPIO_BASE + GPIO_GPFSEL3_OFFSET)
#define GPIO_GPFSEL4 MMIO32(GPIO_BASE + GPIO_GPFSEL4_OFFSET)
#define GPIO_GPFSEL5 MMIO32(GPIO_BASE + GPIO_GPFSEL5_OFFSET)

// GPIO Function Select Enum
enum GPIO_FSEL : u32 {
    GPIO_FSEL_IN   = 0b000,
    GPIO_FSEL_OUT  = 0b001,
    GPIO_FSEL_ALT0 = 0b100,
    GPIO_FSEL_ALT1 = 0b101,
    GPIO_FSEL_ALT2 = 0b110,
    GPIO_FSEL_ALT3 = 0b111,
    GPIO_FSEL_ALT4 = 0b011,
    GPIO_FSEL_ALT5 = 0b010,
};

void gpio_set_function(u32 pin, u32 function_select);



void gpio_set_pull(u32 pin, u32 function_select);
