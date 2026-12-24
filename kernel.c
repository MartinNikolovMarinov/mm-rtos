#include "cpu.h"
#include "str.h"
#include "types.h"
#include "uart.h"

extern u64 asm_add(u64 a, u64 b);

void kernel_main(void) {
    uart_init();

    uart_put_str_view(cstr_to_str_view("Initializing kernel...\r\n"));

    u32 ex_level = cpu_get_el();
    uart_put_str_view(cstr_to_str_view("Execution Privilege Level: "));
    uart_put_u32(ex_level);
    uart_put_char('\n');

    uart_put_str_view(cstr_to_str_view("Kernel initialized successfully.\r\n"));
}
