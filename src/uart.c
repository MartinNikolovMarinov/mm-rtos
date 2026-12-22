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

    // 8 data bits, no parity, one stop bit; enable FIFOs.
    UART0_LCRH = UART0_LCRH_WLEN_8 | UART0_LCRH_FLAG_FEN;

    // Enable the UART and its transmitter.
    UART0_CR = UART0_CR_FLAGS_UARTEN | UART0_CR_FLAGS_TXE;

    // TODO: Configure GPIO
    // gpio_set_function(14, GPIO_FSEL_ALT0);
    // gpio_set_function(15, GPIO_FSEL_ALT0);

    // gpio_set_pull(14, GPIO_PULL_NONE);
    // gpio_set_pull(14, GPIO_PULL_UP);
}

void uart_putc(char c) {
    while (true) {
        bool transmit_fifo_is_full = UART0_FR & UART0_FR_FLAG_TXFF;
        if (!transmit_fifo_is_full) {
            break;
        }
    }

    // Write to the data register to transmit one byte.
    UART0_DR = (uchar)(c);
}

void uart_puts(str_view msg) {
    for (usize i = 0; i < msg.len; i++) {
        uart_putc(msg.data[i]);
    }
}
