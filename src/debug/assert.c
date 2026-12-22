#include "debug/assert.h"

#include "macro_magic.h"
#include "str.h"
#include "uart.h"

#include <stdarg.h>

// TODO: [REFACTOR] Find a better place for this halt cpu logic.
[[noreturn]] void halt_cpu() {
    // TODO: Should probably stop interupts and preemption here.
    // TODO: Should probably halt all CPU cores.

    while (true) {
        asm volatile("wfe");
    }

    UNREACHABLE;
}

// TODO: [PRINTF] replace the uart printing with some printf implementation.
//                I am not sure what device should be the standard out in the long term; using uart for now.

void raise_panic(const char* expr, const char* file, u32 line, const char* function, const char* fmt, ...) {
    uart_put_str_view(cstr_to_str_view("PANIC( "));
    uart_put_str_view(cstr_to_str_view(expr));
    uart_put_str_view(cstr_to_str_view(" ) "));
    uart_put_str_view(cstr_to_str_view(file));
    uart_put_char(':');

    char line_buf[32];
    str line_text = { .data = line_buf };
    u32_to_str(line, &line_text);
    uart_put_str_view(str_to_str_view(line_text));

    uart_put_str_view(cstr_to_str_view(" @ "));
    uart_put_str_view(cstr_to_str_view(function));

    if (fmt && *fmt) {
        uart_put_str_view(cstr_to_str_view(" -- "));
        va_list args;
        va_start(args, fmt);
        // TODO: [PRINTF] Pass fmt and args to a formatter. For now, print fmt literally.
        uart_put_str_view(cstr_to_str_view(fmt));
        va_end(args);
    }

    uart_put_str_view(cstr_to_str_view("\r\n"));

    halt_cpu();
}
