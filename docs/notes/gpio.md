# General Purpose Input/Output (GPIO)

At the most basic level, GPIO (General-Purpose Input/Output) refers to a set of programmable pins that can be used to send and receive digital electrical signals. Unlike dedicated interface pins, GPIO pins are not restricted to a specific function. Instead, their purpose and direction (input or output) can be configured through software.

The BCM2837 SoC has 54 GPIO lines. Each can be configured in one of three ways:

- **Input** — Read an electrical signal, such as a button press.
- **Output** — Produce an electrical signal, such as turning on an LED.
- **Alternate function** — Connect the pin to an internal peripheral, such as UART, SPI or I2C.

# GPIO pin

A GPIO pin is a physical electrical connection that can represent two digital states.

| State | Voltage | Binary |
|---|---|---|
| LOW | 0 V | 0 |
| HIGH | 3.3 V | 1 |

The GPIO controller determines how the chip interacts with that connection.

Here is a simplified version of Figure 6-1 on page 89 in the manual.
```
                 Inside BCM2837
┌─────────────────────────────────────┐
│                                     │
│ GPIO Output ───┐                    │
│                │                    │
│ UART ──────────┤   Multiplexer      │
│                ├──►  (MUX) ─────────┼──► Pin
│ SPI ───────────┤       ▲            │
│                │       │            │
│ Other ─────────┘       │            │
│                        │            │
│                Function Select      │
│                   Register          │
│                                     │
│ GPIO Input ◄────────────────────────┼─── Pin
│                                     │
└─────────────────────────────────────┘
```

A **multiplexer** (MUX) is an electronic switch that selects one of several signals. The CPU controls that switch through the **GPIO Function Select registers** (GPFSEL). This allows the same physical pin to serve different purposes.

## Configuring a GPIO pin

Each GPIO pin has 3 configuration bits that determine its function.

| Binary | Function |
|---|---|
| 000 | Input |
| 001 | Output |
| 100 | Alternate function 0 |
| 101 | Alternate function 1 |
| 110 | Alternate function 2 |
| 111 | Alternate function 3 |
| 011 | Alternate function 4 |
| 010 | Alternate function 5 |

Each pin has a predefined set of hardware connections. These are documented in section 6.2, page 102.

For example, consider GPIO14.
| Configuration | Purpose |
|---|---|
| Input | Read an electrical signal |
| Output | Manually drive HIGH or LOW |
| ALT0 | UART0 transmit (TXD0) |
| ALT1 | SD6 |
| ALT5 | UART1 transmit (TXD1) |

When you configure GPIO14 as ALT0, the UART0 peripheral takes control of its output.

CPU → UART0 → GPIO14 → External device

The CPU can now write a character to UART0_DR, and the UART hardware generates the electrical signals automatically.

## Pull-up and pull-down resistors

When a GPIO input is not externally driven, its voltage can fluctuate unpredictably. This is called a **floating input**.

* **Pull-up**: weakly connects the pin to 3.3 V, establishing a default logical HIGH.
* **Pull-down**: weakly connects the pin to GND, establishing a default logical LOW.
* **Disabled**: neither internal resistor is connected.

![resitor pull up and down](../imgs/resistor_pull_up_and_down.png)
