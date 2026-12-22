#include "cpu.h"
#include "gpio.h"
#include "types.h"

void gpio_set_function(u32 pin, GPIO_FSEL gpfsel_func_select) {
    u32 reg_offset = pin / 10;
    u32 shift = (pin % 10) * 3;

    volatile u32* gpfsel_reg = (volatile u32*)(GPIO_BASE) + reg_offset;

    u32 value = *gpfsel_reg;
    value &= ~(0b111U << shift); // zero out the value for the selected pin.
    value |= (gpfsel_func_select & 0b111U) << shift; // set the new value for the pin
    *gpfsel_reg = value;
}

void gpio_set_pull(u32 pin, GPIO_GPPUD_FUNC gppud_func_select) {
    // Select the pull-up/down configuration.
    GPIO_GPPUD = gppud_func_select;

    // Cycle delay here to allow the control signal to settle.
    cpu_delay_cycles(150);

    // Apply the configuration to the selected GPIO pin
    if (pin < 32) {
        GPIO_GPPUDCLK0 = 1u << pin;
    }
    else {
        GPIO_GPPUDCLK1 = 1u << (pin - 32);
    }

    // Cycle delay here to allow the control signal to settle.
    cpu_delay_cycles(150);

    // Clear the control signal.
    GPIO_GPPUD = 0;

    // Reset the clock signals.
    GPIO_GPPUDCLK0 = 0;
    GPIO_GPPUDCLK1 = 0;
}
