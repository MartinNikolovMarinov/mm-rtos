#include "macro_magic.h"
#include "str.h"
#include "types.h"
#include "uart.h"
#include "gpio.h"

extern u64 asm_add(u64 a, u64 b);

void kernel_main(void) {
    uart_init();

    defer {
        uart_puts(cstr_to_str_view("defer testing"));
    };

    u64 sum = asm_add(2, 3);

    const char *message = "Hello, world!\n2 + 3 = ";
    while (*message) {
        uart_putc(*message++);
    }

    // Convert this example's single-digit result to an ASCII character.
    uart_putc((char)('0' + sum));
    uart_putc('\n');
}
