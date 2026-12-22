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
#define GPIO_GPPUD_OFFSET   0x94
#define GPPUDCLK0_OFFSET    0x98
#define GPPUDCLK1_OFFSET    0x9C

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
typedef enum GPIO_FSEL : u32 {
    GPIO_FSEL_IN   = 0b000,
    GPIO_FSEL_OUT  = 0b001,
    GPIO_FSEL_ALT0 = 0b100,
    GPIO_FSEL_ALT1 = 0b101,
    GPIO_FSEL_ALT2 = 0b110,
    GPIO_FSEL_ALT3 = 0b111,
    GPIO_FSEL_ALT4 = 0b011,
    GPIO_FSEL_ALT5 = 0b010,
} GPIO_FSEL;

/**
 * \brief Configures a GPIO pin as an input, an output, or an alternate peripheral function.
 *
 * Updates only the pin's three-bit field in the GPIO Function Select Registers (GPFSELn) described in
 * Chapter 6, section 6.1, tables 6-2 through 6-7. See section 6.2, page 102, for alternate function assignments.
 *
 * @param pin - the GPIO pin to configure [0..53].
 * @param gpfsel_func_select - the function to assign to the pin.
 */
void gpio_set_function(u32 pin, GPIO_FSEL gpfsel_func_select);

// GPPUD - GPIO Pin Pull-up/down Enable - RW
//
// Controls which type of internal pull resistor is to be applied to the selected GPIO pins.
//
// Binary   Function
// 00       Disable pull-up/down
// 01       Enable pull-down
// 10       Enable pull-up
// 11       Reserved
//
// Writing to this register alone does not change the pull configuration of any GPIO pin. It establishes the
// configuration that will subsequently be applied through the clock registers.
#define GPIO_GPPUD MMIO32(GPIO_BASE + GPIO_GPPUD_OFFSET)

typedef enum GPIO_GPPUD_FUNC : u32 {
    GPIO_GPPUD_FUNC_PULL_NONE = 0b00,
    GPIO_GPPUD_FUNC_PULL_DOWN = 0b01,
    GPIO_GPPUD_FUNC_PULL_UP   = 0b10,
} GPIO_GPPUD_FUNC;

// GPPUDCLK0 - GPIO Pin Pull-up/down Enable Clock 0 - RW
//
// Selects which GPIO pins, from GPIO 0 through GPIO 31, receive the configuration specified in GPPUD.
// Each bit corresponds to one GPIO pin.
#define GPIO_GPPUDCLK0 MMIO32(GPIO_BASE + GPPUDCLK0_OFFSET)

// GPPUDCLK1 - GPIO Pin Pull-up/down Enable Clock 1 - RW
//
// Selects which GPIO pins, from GPIO 32 through GPIO 53, receive the configuration specified in GPPUD.
// Each bit corresponds to one GPIO pin.
#define GPIO_GPPUDCLK1 MMIO32(GPIO_BASE + GPPUDCLK1_OFFSET)

/**
 * \brief This function controls the actuation of internal pull-downs on the respective GPIO pin.
 *
 * Implements the sequence described in gppud_func_select Chapter 6, section 6.1, page 101, under GPIO Pull-up/down
 * Clock Registers (GPPUDCLKn).
 *
 * @param pin - one of the gpio pins to configure [0..53]
 * @param gppud_func_select - the selected pull-up/down configuration.
 */
void gpio_set_pull(u32 pin, GPIO_GPPUD_FUNC gppud_func_select);
