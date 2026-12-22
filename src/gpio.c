#include "gpio.h"
#include "types.h"

void gpio_set_function(u32 pin, u32 function_select) {
    (void) function_select;

    u32 reg_offset = pin / 10;
    u32 shift = (pin % 10) * 3;

    volatile u32* gpfsel_reg = (volatile u32*)(GPIO_BASE) + reg_offset;

    u32 value = *gpfsel_reg;
    value &= ~(0b111U << shift); // zero out the value for the selected pin.
    value |= (function_select & 0b111U) << shift; // set the new value for the pin
    *gpfsel_reg = value;
}

void gpio_set_pull(u32 pin, u32 function_select) {
    (void) pin;
    (void) function_select;
    // TODO:
}
