#include "types.h"

extern u64 asm_add(u64 a, u64 b);

#define UART0_BASE 0x3F201000UL

#define UART0_DR (*(volatile u32 *)(UART0_BASE + 0x00))
#define UART0_FR (*(volatile u32 *)(UART0_BASE + 0x18))

#define UART_FR_TXFF (1U << 5)

#define UART0_LCRH (*(volatile u32 *)(UART0_BASE + 0x2C))
#define UART0_CR   (*(volatile u32 *)(UART0_BASE + 0x30))
#define UART0_IMSC (*(volatile u32 *)(UART0_BASE + 0x38))
#define UART0_ICR  (*(volatile u32 *)(UART0_BASE + 0x44))

#define UART_LCRH_FEN    (1U << 4)
#define UART_LCRH_WLEN8  (3U << 5)
#define UART_CR_UARTEN   (1U << 0)
#define UART_CR_TXE      (1U << 8)

void uart_init(void) {
    // Disable the UART while configuring it.
    UART0_CR = 0;

    // Disable interrupts: uart_putc() uses polling.
    UART0_IMSC = 0;

    // Clear pending UART interrupts.
    UART0_ICR = 0x7FF;

    // 8 data bits, no parity, one stop bit; enable FIFOs.
    UART0_LCRH = UART_LCRH_WLEN8 | UART_LCRH_FEN;

    // Enable the UART and its transmitter.
    UART0_CR = UART_CR_UARTEN | UART_CR_TXE;
}

void uart_putc(char c) {
    while (UART0_FR & UART_FR_TXFF) {
        // Wait until the transmit FIFO has space.
    }

    UART0_DR = (unsigned char)c;
}

void kernel_main(void) {
    uart_init();

    u64 sum = asm_add(2, 3);

    const char *message = "Hello, world!\n2 + 3 = ";
    while (*message) {
        uart_putc(*message++);
    }

    // Convert this example's single-digit result to an ASCII character.
    uart_putc((char)('0' + sum));
    uart_putc('\n');
}
