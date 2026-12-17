/*
 * The main purpose of this link script is to instruct the linker how to combine the sections from individual object
 * files into a single executable.
 */

/*
 * Define _start as the executable's entry-point symbol.
 * The linker resolves its address and writes it into the ELF header's e_entry field.
 */
ENTRY(_start)

/* Define the output sections of the executable. */
SECTIONS
{
    /* The special symbol . represents the location counter - the current address at which the linker is placing code or data. */
    . = 0x80000; /* Sets the initial location to 0x80000 (512KiB) */

    /*
     * Define an output section named .text .
     *
     * The wild card syntax does the following:
     *  1. '*'         - means all input object files (like boot.o, kernel.o, etc.)
     *  2. '(.text)'   - means input sections named exactly '.text'
     *  3. '(.text.*)' - means input sections beginning with '.text.'
     *
     * Placing '*(.text.boot)' first orders the .text.boot section first in the resulting binary.
     *
     * KEEP - Prevents the sectopm from being removed when linker garbage collection (--gc-sections) is enabled.
     *
     * This is done in order to put the boot section from each file at the beginning of the executable.
     *
     * For example, if you have the following files:
     *   boot.o
     *       .text.boot
     *
     *   kernel.o
     *       .text.kernel_main
     *       .text.kernel_panic
     *
     *   uart.o
     *       .text.uart_init
     *       .text.uart_write
     *
     * The linker might combine these in the following order:
     * .text.boot (starting at 0x80000) -- guaranteed to be first
     * .text.kernel_main
     * .text.kernel_panic
     * .text.uart_init
     * .text.uart_write
    */
    .text : { KEEP(*(.text.boot)) *(.text .text.*) }

    /*
     * Define an output section with all Read-only Data sections from all files.
     * TODO: This memory is not automatically read-only the kernel needs to configure the MMU and page permissions to
     * enforce this property.
     *
     * Things that typically go into this section:
     *
     * const char kernel_name[] = "MM Kernel";
     * const uint32_t version = 1;
     * const uint32_t lookup_table[] = {
     *     10, 20, 30, 40
     * };
    */
    .rodata : { *(.rodata .rodata.*) }

    /*
     * Define an output section with all Writable Data sections from all files.
     * TODO: Same comment as for rodata permissions.
     *
     * Things that typically go into this section:
     *
     * uint32_t counter = 42;
     * static uint64_t freq = 1000000;
     *
     * These initial values are physically stored in the kernel image.
     */
    .data : { *(.data .data.*) }

    /*
     * Define an output section with all Zero-Initialized Data sections from all files.
     * This section contains uninitialized or zero-initialized global and static variables.
     *
     * Things that typically go into this section:
     *
     * uint32_t flags;
     * static uint64_t counter = 0;
     * uint8_t memory_pool[1024 * 1024];
     *
     * C guarantees that objects with static storage duration that lack an explicit initializer are zero-initialized.
     * This is guaranteed by the kernel boot.S code.
     *
     * NOLOAD instructs the linker that this section does not require initialized contents to be loaded from the
     * executable. In this ELF layout, it normally results in a SHT_NOBITS section. For example, a 1 MiB
     * zero-initialized array requires 1 MiB of runtime memory without requiring 1 MiB of zero bytes in the raw kernel
     * image.
     *
     * ALIGN(8) specifies an 8-byte output section alignment.
     *
     * __bss_start and __bss_end are linker definitions that allow the kernel's code to refer to the start and end of
     * the bss section. The bss boundaries are 8 byte aligned.
     *
     * '*(COMMON)' - Collects common symbols, which may be emitted for tentative C definitions.
     * This is only required when linking object files compiled with `-fcommon`, either enabled explicitly or used
     * by default in older compilers.
     */
    .bss (NOLOAD) : ALIGN(8) {
        __bss_start = .;
        *(.bss .bss.*) *(COMMON)
        . = ALIGN(8); /* Important to align the end of bss to 8 bytes! */
        __bss_end = .;
    }

    /*
     * Reserves a region of memory for the initial kernel stack.
     *
     * '. += 0x4000' - advances the location counter by 0x4000 = 16384 bytes = 16 KiB
     *
     * This does not require sorting 16 KiB of data in the kernel image.
     *
     * ALIGN(16) - the AArch64 procedure call standard requires 16-byte stack alignment at public function interfaces.
     * AArch64 also imposes stack alignment requirements when accessing memory through SP, subject to the architectural
     * configuration. Combined with a stack size that is divisible by 16, this ensures that __stack_top is correctly
     * aligned.
     *
     * __stack_top - the top of the stack is defined because the stack grows towards lower memory addresses for AArch64.
     *
     * The linker reserves the region, but it does not initialize the processor's stack pointer.
     * That is the responsibility of the kernel boot code.
     *
     * TODO: The reserved stack region needs to be protected against stack overflow in the kernel code.
     */
    .stack (NOLOAD) : ALIGN(16) {
        . += 0x4000;
        __stack_top = .;
    }
}
