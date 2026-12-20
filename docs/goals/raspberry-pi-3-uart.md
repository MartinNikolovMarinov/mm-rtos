# First serial output on the Raspberry Pi 3 B+

The goal is to boot MM-RTOS directly from the SD card and see the same two lines that QEMU prints.

```text
Hello, world!
2 + 3 = 5
```

Start with [kernel.c](../kernel.c) open beside this guide. Find the assignment to `UART0_DR` in `uart_putc()`. Suppose we write the letter `A` there. **How does the debug adapter know which wire to read and how long each bit lasts?** Those two questions explain most of the work left in Step 2.

The examples target the **BCM2837B0 on the Pi 3 B+**, UART0 (the Arm PL011), and a 3.3 V serial adapter. The first exercise only needs transmission. The snippets illustrate changes to make as you work through the guide. They aren't a complete driver.

## 1. Keep the two builds close

The Pi firmware loads the raw `kernel8.img` at `0x80000` in the standard 64-bit configuration. [linker.ld](../linker.ld) puts the boot code there first. [boot.S](../boot.S) parks secondary cores that reach it, sets up the stack, clears BSS and calls `kernel_main()`. The same startup path works for the QEMU `raspi3b` machine.

The deliberate difference comes **after** `kernel_main()` returns. With `MM_RUNNING_IN_QEMU=1`, the assembly issues `hlt #0xf000` to request an exit through semihosting. With the flag set to zero, execution falls through to the `wfe` loop. That loop is the expected end of this example on the board.

### Review of the current presets

[CMakeLists.txt](../CMakeLists.txt) converts the option to a numeric preprocessor definition with `$<BOOL:${MM_RUNNING_IN_QEMU}>`. That works for both C and preprocessed assembly.

In [CMakePresets.json](../CMakePresets.json), the hidden base preset sets the option to `OFF`, but **both visible presets override it with `ON`**. The QEMU launch scripts already pass `-DMM_RUNNING_IN_QEMU=ON`. Removing just the two visible overrides would make a plain configure default to hardware while keeping the two presets. Until then, be explicit.

Run one configure command from the repository root, followed by the build.

```sh
# Hardware
cmake --preset clang-debug -DMM_RUNNING_IN_QEMU=OFF
cmake --build build
grep '^MM_RUNNING_IN_QEMU:' build/CMakeCache.txt
```

Expect the cache entry to end in `=OFF`. For an independent check, run `llvm-objdump -d build/kernel.elf` and inspect the instruction after the call to `kernel_main`. The hardware build should reach `wfe` without executing a semihosting trap.

```sh
# Emulator
cmake --preset clang-debug -DMM_RUNNING_IN_QEMU=ON
cmake --build build
```

Substitute `clang-release` for an optimized build. Both configurations write to `build/kernel8.img`. Running either QEMU launcher reconfigures that directory for QEMU debug. **Reconfigure for hardware and rebuild before copying the image to the SD card.** A build alone reuses cached settings.

Two small script review notes for later edits

- In [run_qemu.sh](../scripts/run_qemu.sh) and [start_debug_qemu.sh](../scripts/start_debug_qemu.sh), quote the paths as `cmake -S "$project_dir" -B "$build_dir" ...` so spaces in the project path work.
- In the debug launcher, check `[[ -f qemu-debug.pid ]]` because the PID file is a regular file. After changing into `build/`, invoke the stop script as `bash "$project_dir/scripts/stop_debug_qemu.sh"`.

## 2. Follow a byte from C to the header

```text
uart_putc('A')
    │ writes 0x41 to UART0_DR
    ▼
PL011 transmit FIFO           queues bytes while the transmitter is busy
    ▼
Shift register                sends one bit at a time at the configured rate
    ▼
TXD0                          internal output signal of UART0
    ▼
GPIO function selector        connects TXD0 to GPIO14 when set to ALT0
    ▼
GPIO14, physical pin 8 ─────► adapter RX ─────► serial terminal
```

QEMU can deliver a byte from the emulated UART to the host terminal without a physical wire. Seeing the message there gives us confidence in the C code and the data register access. It leaves two things untested on the board, the pin routing and the electrical timing.

### Memory-mapped I/O

The CPU uses ordinary load and store instructions to access peripheral registers. The address determines which device receives the operation. For these peripherals the [Broadcom manual](BCM2835-ARM-Peripherals.pdf) gives bus addresses. With the MMU off, our Pi 3 code uses the corresponding ARM physical addresses.

| Peripheral | Bus address in manual | Pi 3 ARM physical address |
|---|---|---|
| GPIO | `0x7E200000` | `0x3F200000` |
| PL011 UART0 | `0x7E201000` | `0x3F201000` |

```c
#define PERIPHERAL_BASE 0x3F000000UL
#define GPIO_BASE       (PERIPHERAL_BASE + 0x200000UL)
#define UART0_BASE      (PERIPHERAL_BASE + 0x201000UL)
#define GPFSEL1         (*(volatile u32 *)(GPIO_BASE + 0x04))
```

Read the last line from the inside out. Add the byte offset, interpret the address as a pointer to a 32-bit register, then dereference it. The [project types](../include/types.h) define `u32` as `uint32_t`. A 64-bit CPU can access 32-bit registers.

`volatile` tells the compiler that each register access matters. For example, the UART can change its status between two reads without any C assignment. Volatile alone doesn't provide a hardware delay, atomicity or a CPU memory barrier. See the manual's section on peripheral access ordering when moving between GPIO and UART.

## 3. Exercise 2.1 — Route UART0 to the header

A multiplexer selects which internal signal controls a pin. Each pin has its own list of alternate functions. Look up GPIO14 and GPIO15 in the alternate function table in Chapter 6 of the manual.

| GPIO number | Header pin | ALT0 | ALT5 |
|---|---|---|---|
| 14 | 8 | TXD0, PL011 transmit | TXD1, Mini UART transmit |
| 15 | 10 | RXD0, PL011 receive | RXD1, Mini UART receive |

Use the **GPIO number** in the register calculations. Use the **header pin** when connecting the wire. For the first print, configure GPIO14 alone. GPIO15 is a useful second example when you add reception.

### Find the register and field

Each 32-bit function selection register holds ten 3-bit fields, leaving the top two bits reserved. `GPFSEL0` covers GPIO0–9, `GPFSEL1` covers GPIO10–19 and so on through `GPFSEL5`, which only needs GPIO50–53. Consecutive registers are four bytes apart.

```c
u32 index = pin / 10;
u32 shift = (pin % 10) * 3;
```

For GPIO14, integer division gives index 1. The remainder is 4, so the field starts at bit 12. GPIO15 starts at bit 15.

```text
GPFSEL1
bits   31:30   29:27  ...  20:18   17:15   14:12   11:9  ...  2:0
pin     --       19   ...    16      15      14      13  ...   10
                                    RXD0    TXD0
```

Three bits give eight choices. The hardware encoding is easy to misread.

| Function | Input | Output | ALT0 | ALT1 | ALT2 | ALT3 | ALT4 | ALT5 |
|---|---|---|---|---|---|---|---|---|
| Bits | `000` | `001` | `100` | `101` | `110` | `111` | `011` | `010` |

**ALT0 is encoded as 4.** Writing zero would make the pin an input.

### Change only GPIO14

```c
u32 value = GPFSEL1;       // Read all ten fields.
value &= ~(7U << 12);      // Clear bits 14:12.
value |=  (4U << 12);      // Insert ALT0, binary 100.
GPFSEL1 = value;           // Write the other fields back unchanged.
```

Why clear before setting? Imagine the old field was `001` (output). OR with `100` would produce `101` (ALT1). Clearing all three bits first makes the result independent of the previous setting. The mask `7U` is binary `111`. Shifting places it over the field and `~` inverts it so AND preserves every other bit.

For both pins together, the clear mask is `(7U << 12) | (7U << 15)` and the value to insert is `(4U << 12) | (4U << 15)`.

**Try it.** Write `gpio_set_function(u32 pin, u32 function)`. Handle pins outside 0–53 and encodings above 7 before accessing a register. Use `GPIO_BASE + 4UL * index` for a byte address. If you use a `volatile u32 *` instead, indexing already scales by four. Test your arithmetic on GPIO9 and GPIO10, which sit across a register boundary.

## 4. Exercise 2.2 — Understand the pull resistors

An undriven input can float, so electrical noise can change the value it reads. A pull-up weakly connects the pin to 3.3 V. A pull-down weakly connects it to ground. An active transmitter can drive the line against a weak pull.

```text
Pull-up                 Pull-down
  3.3 V                   GPIO ─── external signal
    │                       │
   [R]                     [R]
    │                       │
  GPIO ─── external signal  GND
```

UART idles high. TXD0 actively drives GPIO14, so disabling its pull is reasonable. A pull-up on GPIO15 can keep RX idle when the adapter is unplugged. For transmit-only output, leave GPIO15 alone. Pull configuration is usually less important for a driven TX pin than correct routing and baud rate.

On the Pi 3, `GPPUD` at GPIO offset `0x94` selects a setting. `GPPUDCLK0` at `0x98` applies that setting to selected pins 0–31. Bit 14 now means GPIO14 directly. There are no three-bit fields in this second register.

| GPPUD value | Effect |
|---|---|
| 0 | Disable pulls |
| 1 | Pull down |
| 2 | Pull up |
| 3 | Reserved |

Follow Chapter 6, Table 6-29. This is pseudocode for disabling the GPIO14 pull.

```text
write 0 to GPPUD
wait 150 cycles for setup
write 1 << 14 to GPPUDCLK0
wait 150 cycles for hold
write 0 to GPPUD
write 0 to GPPUDCLK0
```

The first delay lets the setting settle. The second keeps it stable while the pin captures it. Clearing the controls afterward leaves the selected pull latched. To give RX a different pull, repeat the sequence with its own setting and mask.

**Try it.** Explain why an empty C loop can vanish in an optimized build. The manual specifies cycles without giving a portable C loop count. Avoid assuming that 150 ARM instructions measure the required interval. Use a timer with a known frequency and a conservative delay when implementing this sequence.

## 5. Exercise 2.3 — Set the bit timing

The sender and receiver share no clock wire. Both must agree on the bit duration. At 115200 baud each bit lasts about 8.68 microseconds. With 8 data bits, no parity and 1 stop bit (8N1), the start bit brings the total to 10 bits per character.

```text
Character 'A' = 0x41 = 01000001 in ordinary binary notation

Wire order     idle  start  D0 D1 D2 D3 D4 D5 D6 D7  stop  idle
Level            1     0     1  0  0  0  0  0  1  0    1     1
```

The least significant bit goes first. One character takes about 86.8 microseconds, giving a maximum of 11,520 bytes per second with no gaps.

### Work out the PL011 divisors

Use the **UART0 reference clock**, independent of the CPU clock. For this example request `init_uart_clock=48000000` in the firmware configuration. See [Raspberry Pi's clock setting](https://www.raspberrypi.com/documentation/computers/legacy_config_txt.html#init_uart_clock) and Chapter 13 of the Broadcom manual.

```text
divisor = UART clock / (16 × baud)
        = 48,000,000 / (16 × 115,200)
        = 26.0416667

IBRD = integer part                 = 26
FBRD = round(fractional part × 64)  = round(2.6667) = 3
```

The 16 comes from the PL011's internal timing. The 64 comes from the six bits in the fractional register. A stored value of 3 represents 3/64. Checking in reverse gives about 115177 baud, roughly 0.02% below the target.

```c
#define UART0_IBRD (*(volatile u32 *)(UART0_BASE + 0x24))
#define UART0_FBRD (*(volatile u32 *)(UART0_BASE + 0x28))

// Inside uart_init(), with UART0 disabled
UART0_IBRD = 26;
UART0_FBRD = 3;
UART0_LCRH = UART_LCRH_WLEN8 | UART_LCRH_FEN;
```

**Write LCRH last, even if its value is unchanged.** The PL011 applies the divisor and line settings together when you write the line control register. See [Arm's PL011 operation reference](https://support.arm.com/documentation/ddi0183/f/functional-overview/operation/uart-operation?lang=en).

**Try it.** Calculate the divisors for 9600 baud with the same clock. You should get 312 and 32. The arithmetic here can be done on paper. The kernel doesn't need floating-point instructions.

## 6. Exercise 2.4 — Put the driver together

Compare this sequence with `uart_init()` in [kernel.c](../kernel.c). The project already masks interrupts, clears pending events, selects 8N1 with a FIFO and enables transmission.

1. If preserving earlier output matters, let the transmitter drain while it is still enabled. Check `FR.BUSY` (bit 3). The current example assumes no other code is writing concurrently.
2. Disable UART0 with `CR = 0`. Allow any current character to finish and clear `LCRH.FEN` to flush the FIFO before reprogramming. See the `UART_CR` discussion on page 185 of the manual.
3. Route GPIO14 to ALT0 and configure its pull as needed.
4. Mask UART interrupts with `IMSC = 0`. Clear pending interrupt flags by writing `0x7FF` to `ICR`.
5. Write `IBRD`, then `FBRD`, then `LCRH` for 8N1 with the FIFO enabled.
6. Set `CR.UARTEN` and `CR.TXE`. Receive enable can wait until you implement input.
7. Send the message using the existing `uart_putc()`.

**Why does the print loop check a different flag?** `FR.TXFF` (bit 5) means the transmit FIFO is full. As soon as one slot is free, the CPU can queue another byte. `FR.BUSY` stays set while transmission is in progress, including the final stop bit. Waiting for idle after each byte would waste the FIFO's capacity.

Keep the GPIO and UART code common to both targets. Run QEMU after each exercise to catch regressions. Use the board to check routing and timing.

## 7. Check the first boot

For this direct boot experiment, use the standard Pi 3 firmware files, the board's device tree and the `disable-bt` overlay on the FAT boot partition. The relevant `config.txt` settings are shown below.

```ini
arm_64bit=1
kernel=kernel8.img
enable_uart=1
dtoverlay=disable-bt
init_uart_clock=48000000
```

The Pi 3 normally assigns PL011 to Bluetooth. The overlay describes the changed assignment in the device tree. This kernel doesn't process the device tree, so keep the explicit GPIO setup. See [Raspberry Pi UART configuration](https://www.raspberrypi.com/documentation/computers/configuration.html#configure-uarts).

With power disconnected, connect Pi pin 6 to adapter ground and Pi pin 8 to adapter RX. Leave adapter power and TX disconnected for this test. Use 3.3 V logic and power the Pi separately. Open the terminal at **115200, 8N1, no flow control** before powering on. The kernel prints only once.

| Observation | First thing to check |
|---|---|
| QEMU works, board is silent | Check the boot image, common ground, TX to RX wiring and GPIO14 ALT0. Silence alone doesn't prove the CPU failed to boot. |
| Consistent garbled characters | Check terminal settings, UART clock, divisors and the final LCRH write. |
| The second line starts too far right | The example sends LF only. Send `\r\n` if the terminal needs carriage return too. |
| Correct output, then silence | Expected. The kernel returns to the parking loop. |

For a first reading, stop after Exercise 2.1 and work out the GPIO14 mask by hand. Once you can explain why it preserves GPIO13 and GPIO15, the same method applies to many other peripheral registers.
