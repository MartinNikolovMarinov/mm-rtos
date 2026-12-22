#include "gpio.h"
#include "str.h"
#include "uart.h"

void uart_init(void) {
    // Disable the UART while configuring it.
    UART0_CR = 0;

    // Disable interrupts.
    UART0_IMSC = 0;

    // Clear pending UART interrupts.
    UART0_ICR = UART0_ICR_ALL;

    // TODO: use a mailbox get clock rate to take the clock and do this calculation properly.
    // Configure 115200 baud assuming a 48 MHz UART clock.
    UART0_IBRD = 26;
    UART0_FBRD = 3;

    // 8 data bits, no parity, one stop bit; enable FIFOs.
    UART0_LCRH = UART0_LCRH_WLEN_8 | UART0_LCRH_FLAG_FEN;

    // Enable the UART and its transmitter.
    UART0_CR = UART0_CR_FLAGS_UARTEN | UART0_CR_FLAGS_TXE;

    // Configure GPIO pin 14 for UART0 data transmission (TXD0).
    gpio_set_function(14, GPIO_FSEL_ALT0);

    // Configure GPIO pin 15 for UART0 data reception (RXD0).
    gpio_set_function(15, GPIO_FSEL_ALT0);

    // Select the disabled pull-up/down configuration.
    gpio_set_pull(14, GPIO_GPPUD_FUNC_PULL_NONE);
    gpio_set_pull(15, GPIO_GPPUD_FUNC_PULL_UP);
}

void uart_put_char(char c) {
    while (true) {
        bool transmit_fifo_is_full = UART0_FR & UART0_FR_FLAG_TXFF;
        if (!transmit_fifo_is_full) {
            break;
        }
    }

    // Write to the data register to transmit one byte.
    UART0_DR = (uchar)(c);
}

void uart_put_str_view(str_view msg) {
    for (usize i = 0; i < msg.len; i++) {
        uart_put_char(msg.data[i]);
    }
}

void uart_put_u32(u32 x) {
    char buf[32];
    str s = { .data = buf, .len = 0 };
    u32_to_str(x, &s);
    uart_put_str_view(str_to_str_view(s));
}
