#include "types.h"
#include "uart.h"
#include "gpio.h"

extern u64 asm_add(u64 a, u64 b);

void kernel_main(void) {
    uart_init();

    for (u32 x = 0; x < 52; x++) {
        gpio_set_function(x, GPIO_FSEL_ALT0);
    }
}
