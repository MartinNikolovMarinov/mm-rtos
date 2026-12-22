#pragma once

#include "str.h"
#include "types.h"

#define UART0_OFFSET 0x00201000UL
#define UART0_BASE (PERIPHERALS_BASE + UART0_OFFSET)

#define UART0_DR_OFFSET   0x00
#define UART0_FR_OFFSET   0x18
#define UART0_LCRH_OFFSET 0x2C
#define UART0_IBRD_OFFSET 0x24
#define UART0_FBRD_OFFSET 0x28
#define UART0_CR_OFFSET   0x30
#define UART0_IMSC_OFFSET 0x38
#define UART0_ICR_OFFSET  0x44

// UARTDR - Data Register - RW
// This register is used to exchange data between the CPU and the UART hardware.
// - Writing to the register places a character into the transmit FIFO.
// - Reading from the register retrieves a character from the receive FIFO.
//
// Bits 0–7 contain the character data. When reading, bits 8–11 provide reception error information.
#define UART0_DR MMIO32(UART0_BASE + UART0_DR_OFFSET)

// UARTFR - Flag Register - R
// This register is a read-only status register that describes the current state of the UART hardware.
// Bit  Flag        Meaning when set
// 0    CTS         Active-low CTS input is asserted
// 3    BUSY        Data is queued or being transmitted, including the final stop bit
// 4    RXFE        Receive FIFO is empty
// 5    TXFF        Transmit FIFO is full
// 6    RXFF        Receive FIFO is full
// 7    TXFE        Transmit FIFO is empty
#define UART0_FR MMIO32(UART0_BASE + UART0_FR_OFFSET)

typedef enum UART0_FR_FLAGS : u32 {
    UART0_FR_FLAG_CTS  = 1 << 0,
    UART0_FR_FLAG_BUSY = 1 << 3,
    UART0_FR_FLAG_RXFE = 1 << 4,
    UART0_FR_FLAG_TXFF = 1 << 5,
    UART0_FR_FLAG_RXFF = 1 << 6,
    UART0_FR_FLAG_TXFE = 1 << 7,
} UART0_FR_FLAGS;

// UARTLCRH - Line Control Register - RW
// This register defines the format of the serial data transmitted and received.
// Bits Name        Description
// 0    BRK         Force the transmit line low after the current character
// 1    PEN         Enable parity
// 2    EPS         Select even parity when set, odd when clear (with SPS clear)
// 3    STP2        Transmit two stop bits when set, one when clear
// 4    FEN         Enable FIFOs
// 6–5  WLEN        Data length: 5, 6, 7 or 8 bits
// 7    SPS         With parity enabled, force the parity bit to 0 if EPS is set or 1 if clear
#define UART0_LCRH MMIO32(UART0_BASE + UART0_LCRH_OFFSET)

typedef enum UART0_LCRH_FLAGS : u32 {
    UART0_LCRH_FLAG_BRK    = 1 << 0,
    UART0_LCRH_FLAG_PEN    = 1 << 1,
    UART0_LCRH_FLAG_EPS    = 1 << 2,
    UART0_LCRH_FLAG_STP2   = 1 << 3,
    UART0_LCRH_FLAG_FEN    = 1 << 4,
    UART0_LCRH_FLAG_SPS    = 1 << 7,
} UART0_LCRH_FLAGS;

typedef enum UART0_LCRH_WLEN : u32 {
    UART0_LCRH_WLEN_MASK = 0b11U << 5, // Length bit mask
    UART0_LCRH_WLEN_5    = 0b00U << 5, // Data length 5
    UART0_LCRH_WLEN_6    = 0b01U << 5, // Data length 6
    UART0_LCRH_WLEN_7    = 0b10U << 5, // Data length 7
    UART0_LCRH_WLEN_8    = 0b11U << 5, // Data length 8
} UART0_LCRH_WLEN;

// UARTCR - Control Register - RW
// The control register controls the operational state of the UART peripheral. It enables or disables the UART, its
// transmitter, its receiver, hardware flow control and loopback mode.
// Bit  Name        Description
// 0    UARTEN      Enable the UART peripheral
// 7    LBE         Enable internal loopback mode
// 8    TXE         Enable transmission
// 9    RXE         Enable reception
// 11   RTS         Assert the active-low RTS output when RTSEN is clear
// 14   RTSEN       Enable RTS hardware flow control
// 15   CTSEN       Enable CTS hardware flow control
#define UART0_CR MMIO32(UART0_BASE + UART0_CR_OFFSET)

typedef enum UART0_CR_FLAGS : u32 {
    UART0_CR_FLAGS_UARTEN = 1 << 0,
    UART0_CR_FLAGS_LBE    = 1 << 7,
    UART0_CR_FLAGS_TXE    = 1 << 8,
    UART0_CR_FLAGS_RXE    = 1 << 9,
    UART0_CR_FLAGS_RTS    = 1 << 11,
    UART0_CR_FLAGS_RTSEN  = 1 << 14,
    UART0_CR_FLAGS_CTSEN  = 1 << 15,
} UART0_CR_FLAGS;

// UARTIMSC - Interrupt Mask Set/Clear Register - RW
// Set a bit to allow the corresponding source to assert the UART interrupt line.
// Clear a bit to mask that source without clearing its pending interrupt.
// Write zero to unsupported bits 0, 2 and 3 and reserved bits 11–31.
// Bit  Name        Interrupt source
// 1    CTSMIM      CTS signal changes
// 4    RXIM        Receive FIFO fills to or above its configured threshold
// 5    TXIM        Transmit FIFO drains to or below its configured threshold
// 6    RTIM        Receive timeout
// 7    FEIM        Framing error
// 8    PEIM        Parity error
// 9    BEIM        Break detection
// 10   OEIM        Receive FIFO overrun
#define UART0_IMSC MMIO32(UART0_BASE + UART0_IMSC_OFFSET)

typedef enum UART0_IMSC_FLAGS : u32 {
    UART0_IMSC_FLAG_CTSMIM = 1U << 1,
    UART0_IMSC_FLAG_RXIM   = 1U << 4,
    UART0_IMSC_FLAG_TXIM   = 1U << 5,
    UART0_IMSC_FLAG_RTIM   = 1U << 6,
    UART0_IMSC_FLAG_FEIM   = 1U << 7,
    UART0_IMSC_FLAG_PEIM   = 1U << 8,
    UART0_IMSC_FLAG_BEIM   = 1U << 9,
    UART0_IMSC_FLAG_OEIM   = 1U << 10,
    UART0_IMSC_FLAG_ALL    = UART0_IMSC_FLAG_CTSMIM | UART0_IMSC_FLAG_RXIM | UART0_IMSC_FLAG_TXIM | UART0_IMSC_FLAG_RTIM |
                             UART0_IMSC_FLAG_FEIM | UART0_IMSC_FLAG_PEIM | UART0_IMSC_FLAG_BEIM | UART0_IMSC_FLAG_OEIM,
} UART0_IMSC_FLAGS;

// UARTICR - Interrupt Clear Register - W
// Write 1 to clear a pending interrupt without changing its mask. Writing 0 has no effect.
// Write the mask directly with = because |= would read this write-only register.
// Write zero to unsupported bits 0, 2 and 3 and reserved bits 11–31.
// Bit  Name        Interrupt cleared
// 1    CTSMIC      CTS signal change
// 4    RXIC        Receive FIFO threshold
// 5    TXIC        Transmit FIFO threshold
// 6    RTIC        Receive timeout
// 7    FEIC        Framing error
// 8    PEIC        Parity error
// 9    BEIC        Break detection
// 10   OEIC        Receive FIFO overrun
#define UART0_ICR MMIO32(UART0_BASE + UART0_ICR_OFFSET)

typedef enum UART0_ICR_FLAGS : u32 {
    UART0_ICR_FLAG_CTSMIC = 1U << 1,
    UART0_ICR_FLAG_RXIC   = 1U << 4,
    UART0_ICR_FLAG_TXIC   = 1U << 5,
    UART0_ICR_FLAG_RTIC   = 1U << 6,
    UART0_ICR_FLAG_FEIC   = 1U << 7,
    UART0_ICR_FLAG_PEIC   = 1U << 8,
    UART0_ICR_FLAG_BEIC   = 1U << 9,
    UART0_ICR_FLAG_OEIC   = 1U << 10,
    UART0_ICR_ALL         = UART0_ICR_FLAG_CTSMIC | UART0_ICR_FLAG_RXIC | UART0_ICR_FLAG_TXIC | UART0_ICR_FLAG_RTIC |
                            UART0_ICR_FLAG_FEIC | UART0_ICR_FLAG_PEIC | UART0_ICR_FLAG_BEIC | UART0_ICR_FLAG_OEIC,
} UART0_ICR_FLAGS;

// TODO: documentation ..
#define UART0_IBRD MMIO32(UART0_BASE + UART0_IBRD_OFFSET)
#define UART0_FBRD MMIO32(UART0_BASE + UART0_FBRD_OFFSET)

void uart_init(void);
void uart_put_char(char c);
void uart_put_str_view(str_view msg);
void uart_put_u32(u32 x);
