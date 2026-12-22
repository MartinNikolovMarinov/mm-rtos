#include "str.h"
#include "types.h"
#include "uart.h"
#include "gpio.h"

extern u64 asm_add(u64 a, u64 b);

void kernel_main(void) {
    uart_init();

    uart_put_str_view(cstr_to_str_view("Hello, Kernel!\r\n"));
}
