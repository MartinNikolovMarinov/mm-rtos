# Booting MM-RTOS from a microSD card on the Raspberry Pi 3 B+

**The first program you supply is `kernel8.img`.** The Pi already knows how to find a bootloader on a FAT filesystem. Raspberry Pi supplies the code that brings up main memory and loads your image. That is why you can boot a kernel that has no SD card driver, filesystem code or custom bootloader.

This guide covers direct 64-bit boot on the **Raspberry Pi 3 Model B+ (BCM2837B0)**. Keep the [UART guide](raspberry-pi-3-uart.md) handy for the part that happens after the processor reaches your code.

## 1. Where does the firmware live?

Firmware is software that controls the hardware at a low level. A bootloader is software whose job is to load the next program. On this Pi, several pieces of firmware share that job.

| Where it lives | What lives there | How it gets there |
|---|---|---|
| Inside the SoC | First-stage boot ROM | Built into the chip at manufacture |
| On the microSD card | `bootcode.bin`, `start.elf` and supporting files | You copy them from Raspberry Pi's firmware distribution |
| In RAM after power-on | Running firmware, hardware description and MM-RTOS image | The boot stages load them from the card |

The Pi 3 B+ uses a different boot path from the EEPROM bootloader on a Pi 4 or 5. There is no EEPROM update or OTP programming step for this experiment. Removing the card also removes the firmware files you supplied. The ROM stays in the chip.

### What happens when you apply power?

```text
VideoCore side of the SoC                         ARM Cortex-A53
─────────────────────────                         ──────────────
Boot ROM                                          Waiting for startup
    │ finds bootcode.bin on the FAT partition
    ▼
bootcode.bin
    │ brings up SDRAM and loads the main firmware
    ▼
start.elf + fixup.dat
    │ firmware settings from config.txt
    │ board description and requested overlays
    │ copies kernel8.img into RAM at 0x80000
    └───────────────────────────────────────────► _start in boot.S
                                                      │ sets up stack and BSS
                                                      ▼
                                                  kernel_main() in kernel.c
                                                      │
                                                      ▼
                                                  UART output
```

1. **Boot ROM.** The first instructions run on the VideoCore side. For SD boot, the ROM looks for `bootcode.bin`. It can load this small program into local cache before main RAM is ready. This answers a chicken-and-egg question about where the first code can run.
2. **Second-stage loader.** `bootcode.bin` initializes SDRAM and loads the main VideoCore firmware. Larger programs can now live in main memory.
3. **Firmware configuration.** The firmware stages read `config.txt`. Some settings influence early startup, while others tell the main firmware which kernel and hardware description to prepare. The diagram groups these settings together for clarity.
4. **ARM handoff.** The firmware places the raw image in RAM and starts the ARM in the selected execution mode. It doesn't search the image for a C function named `kernel_main`. The first bytes at the entry address must already be instructions the processor can execute.

See Raspberry Pi's [BCM2837 boot sequence](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#boot-sequence) for how the ROM chooses between possible boot sources.

## 2. Download one matching set of files

Use Raspberry Pi's official [stable firmware archive](https://github.com/raspberrypi/firmware/archive/refs/heads/stable.zip) or browse the [stable boot directory](https://github.com/raspberrypi/firmware/tree/stable/boot). The archive contains much more than we need. Extract it on your computer and open `firmware-stable/boot/`. Take the five files below from that **same snapshot**. If you browse GitHub individually, use **Download raw file**. Saving a preview page can give you HTML under a convincing filename.

| Path relative to the archive's `boot/` | Who uses it and why |
|---|---|
| [bootcode.bin](https://raw.githubusercontent.com/raspberrypi/firmware/stable/boot/bootcode.bin) | The ROM loads this second-stage program. It starts the SD boot chain on this board. |
| [start.elf](https://raw.githubusercontent.com/raspberrypi/firmware/stable/boot/start.elf) | The main firmware runs on VideoCore. It prepares the board and loads the ARM kernel. |
| [fixup.dat](https://raw.githubusercontent.com/raspberrypi/firmware/stable/boot/fixup.dat) | Companion data used to adjust the firmware's placement in memory for the ARM/VideoCore memory split. Keep it paired with the corresponding `start.elf`. It isn't another executable. |
| [bcm2710-rpi-3-b-plus.dtb](https://raw.githubusercontent.com/raspberrypi/firmware/stable/boot/bcm2710-rpi-3-b-plus.dtb) | The compiled hardware description for the **3 B+**. The firmware selects a base device tree using the board revision. Keep the filename exactly as distributed, including `bcm2710` and `plus`. |
| [overlays/disable-bt.dtbo](https://raw.githubusercontent.com/raspberrypi/firmware/stable/boot/overlays/disable-bt.dtbo) | A change to the base device tree requested by the UART configuration below. Keep it in the `overlays/` subdirectory. |

The first three files are the standard Pi 3 firmware set for this boot path. The last two support the device tree configuration used in this guide. A bare-metal kernel can run without consuming a device tree. The Bluetooth overlay is optional for executing ARM instructions.

**Why keep the device tree files here?** A device tree describes hardware such as memory, peripherals and the pins assigned to them. The firmware loads the base tree, applies requested changes called overlays and makes the resulting description available to the ARM software. The Pi 3 normally assigns PL011 to Bluetooth. `disable-bt` describes a configuration where it is available as the primary serial port.

Our [boot.S](../boot.S) immediately reuses `x0` to read the core ID. It doesn't preserve a device tree pointer for C, and [kernel.c](../kernel.c) has no device tree parser. An overlay cannot replace our GPIO and UART register writes. The [firmware configuration documentation](https://www.raspberrypi.com/documentation/computers/configuration.html#device-trees-overlays-and-parameters) explains how the tree is assembled.

**Leave these out for this experiment**

- `start4.elf` and `fixup4.dat` target the Pi 4 family. The standard Pi 3 pair above is sufficient.
- The firmware repository's `kernel*.img` files contain prebuilt Linux kernels. **Supply your own `kernel8.img`** or you could accidentally boot Linux.
- Linux modules, a root filesystem, an initramfs and `cmdline.txt` have no role in the current example. MM-RTOS doesn't read a kernel command line.

For repeatable builds, record the firmware commit or keep the downloaded archive alongside your build notes. The `stable` branch moves over time. Raspberry Pi's [firmware update guide](https://pip-assets.raspberrypi.com/categories/685-app-notes-guides-whitepapers/documents/RP-003476-WP-3-Updating%20Pi%20firmware.pdf) describes the distribution and matching firmware pairs.

## 3. Create the two project-specific files

### Write `config.txt`

Create a plain text file named exactly `config.txt` in the root of the boot partition. Use one setting per line. Start with this complete file on a fresh card.

```ini
arm_64bit=1
kernel=kernel8.img

enable_uart=1
dtoverlay=disable-bt
init_uart_clock=48000000
```

| Setting | What the firmware does | Why MM-RTOS cares |
|---|---|---|
| `arm_64bit=1` | Starts the ARM in AArch64 mode. | The instructions in `boot.S` are 64-bit ARM instructions. |
| `kernel=kernel8.img` | Selects a file on the boot partition. | This is the name produced by CMake. The explicit choice makes it easy to tell which file will run. |
| `enable_uart=1` | Enables the primary UART during firmware setup. | We want serial output. The kernel still programs the PL011 itself. |
| `dtoverlay=disable-bt` | Requests `overlays/disable-bt.dtbo` and applies it to the base tree. | Keeps the hardware description consistent with using UART0 on the header. |
| `init_uart_clock=48000000` | Requests a 48 MHz reference clock for UART0. | The UART guide derives the 115200 baud divisors 26 and 3 from this frequency. |

The first two lines describe the kernel handoff. The remaining lines support the serial experiment. The firmware reads this file before your kernel runs. Changing it takes effect on the next boot. It doesn't recompile the kernel or change its linked addresses.

See the official [kernel and execution mode options](https://www.raspberrypi.com/documentation/computers/config_txt.html#kernel), [UART configuration](https://www.raspberrypi.com/documentation/computers/configuration.html#configure-uarts) and [UART clock option](https://www.raspberrypi.com/documentation/computers/legacy_config_txt.html#init_uart_clock).

### Build `kernel8.img`

From the repository root, configure explicitly for the board. The QEMU scripts share the build directory and can change the cached flag.

```sh
cmake --preset clang-debug -DMM_RUNNING_IN_QEMU=OFF
cmake --build build
grep '^MM_RUNNING_IN_QEMU:' build/CMakeCache.txt
ls -lh build/kernel.elf build/kernel8.img
```

Check that the cache line ends in `=OFF`. This removes the QEMU semihosting exit after `kernel_main()` returns.

Follow the image from source to RAM in [CMakeLists.txt](../CMakeLists.txt) and [linker.ld](../linker.ld).

```text
boot.S + kernel.c + assembly example
         │ compile and link at 0x80000
         ▼
     kernel.elf       keep on the development machine for symbols and debugging
         │ llvm-objcopy -O binary
         ▼
     kernel8.img      copy this file to the FAT partition
         │ firmware loads the first byte at 0x80000
         ▼
     _start           first instruction in .text.boot
```

The raw image has no ELF header telling the loader where to put it. The linker and firmware must agree on the address. The standard AArch64 load address matches our linker script, so leave `kernel_address` unset. **0x80000 is a RAM address. It is unrelated to the position of the file on the card.**

## 4. Prepare the microSD card

Use a spare card or back up its contents first. **Creating a partition table or formatting a partition destroys existing data.** If the card already has a suitable empty FAT32 partition, skip the formatting steps.

This layout is a simple choice for the experiment. The partition size and label are conveniences.

| Property | Recommended choice |
|---|---|
| Partition table | MBR, called `msdos` in GParted |
| First partition | Primary, starting at 1 MiB |
| Size | 512 MiB is plenty. The remaining space can stay unallocated. |
| Filesystem | FAT32, including on cards supplied as exFAT |
| Volume label | `MMBOOT` so it is easy to recognize |

The partition table tells the ROM where a partition begins. FAT32 provides directories and named files inside that partition. A large card may arrive formatted as exFAT, which is a different filesystem. For this layout there is no need for an active flag, PC boot sector code or a Linux partition.

### On Linux with GParted

1. Run the following read-only command before and after inserting the card. Identify the new device by capacity and model. A USB reader might appear as `/dev/sdb` with partition `/dev/sdb1`. A built-in reader might use `/dev/mmcblk0` and `/dev/mmcblk0p1`. These names are examples only.

   ```sh
   lsblk -o NAME,PATH,SIZE,MODEL,TRAN,FSTYPE,LABEL,MOUNTPOINTS
   ```

2. In GParted, select the **whole card** in the device selector. Verify the capacity again. Stop if it contains your system's `/` or `/home` filesystem. Unmount any mounted partitions on the card.
3. For a fresh layout, choose **Device → Create Partition Table → msdos**. Confirm only after checking the selected device and backup.
4. Select the unallocated space and choose **New**. Set 1 MiB of space before the partition, 512 MiB size, primary partition, FAT32 and label `MMBOOT`. Apply the pending operation.
5. Mount the new partition using the file manager. Run `lsblk` again. On Linux, FAT32 normally appears as `vfat`. Note the mount point for `MMBOOT`.

## 5. Copy files and verify the card

Open the mounted volume. Copy the contents shown below directly into it. If you open the card and see only a directory named `boot`, the files are one level too deep.

```text
MMBOOT/                             ← root of the mounted FAT32 volume
├── bootcode.bin                    ← downloaded
├── start.elf                       ← downloaded
├── fixup.dat                       ← downloaded
├── bcm2710-rpi-3-b-plus.dtb        ← downloaded
├── overlays/
│   └── disable-bt.dtbo             ← downloaded
├── config.txt                      ← written by you
└── kernel8.img                     ← built from MM-RTOS
```

**Do not write `kernel8.img` to the whole card with `dd` or an image flasher.** It contains ARM code and data. A whole-card image would also contain a partition table and filesystem. Writing this kernel over the card would destroy the layout the ROM needs.

From the repository root, set `boot` to the actual mount point reported by `lsblk`. This example checks the copied files without changing them.

```sh
boot="/media/$USER/MMBOOT"
findmnt --mountpoint "$boot"
for file in bootcode.bin start.elf fixup.dat bcm2710-rpi-3-b-plus.dtb \
            overlays/disable-bt.dtbo config.txt kernel8.img
do
    test -s "$boot/$file" || echo "Missing or empty file — $file"
done
cat "$boot/config.txt"
cmp build/kernel8.img "$boot/kernel8.img" && echo "Kernel matches the build"
```

Confirm the mount point belongs to the card, check the settings and look for the match message. Safely eject the card in the file manager and wait for writes to finish before removing it.

## 6. First power-on and later updates

With the Pi powered off, insert the card. Connect the 3.3 V adapter as described in the [UART guide](raspberry-pi-3-uart.md#7-check-the-first-boot). Open the terminal at 115200, 8N1 with flow control disabled, then apply power. The example prints only once.

| Observation | What to investigate |
|---|---|
| No sign of SD activity | Check card seating, power, the FAT32 partition and `bootcode.bin` at its root. |
| Repeating activity LED pattern | Count long and short flashes and consult [Raspberry Pi's LED warning codes](https://www.raspberrypi.com/documentation/computers/configuration.html#led-warning-flash-codes). Check the firmware pair and kernel filename. |
| SD activity but no terminal output | Check the copied image, UART clock, GPIO14 function and wiring. The current example still needs the hardware UART work described in the companion guide. Silence alone cannot locate a boot failure. |
| `Hello, world!` and `2 + 3 = 5`, then silence | ARM startup, the call into C and serial transmission all succeeded. Returning to the parking loop is expected. |

For a normal code change, power down, mount the card on the development machine, rebuild with QEMU disabled and replace **only `kernel8.img`**. Compare, eject and boot again. The firmware and partition layout can stay in place.
