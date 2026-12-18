// Assembler Directives:

// Tells the assembler to place subsequent instructions into an ELF input section named .text.boot.
// The "ax" specifies section attributes:
// a - SHF_ALLOC - Occupies runtime memory
// x - SHF_EXECINSTR - Contains executable instructions
// w - SHF_WRITE - Contains writable data
//
// IMPORTANT: Code in this section is explicitly collected by a linker script and placed before any other section.
.section .text.boot, "ax"

// Defines _start as a globally visible ELF symbol.
.global _start

// Marks _start as a function symbol (STT_FUNC) for linkers, debuggers and disassemblers.
// The .global directive above makes the symbol visible to other object files.
.type _start, %function

// Start boostrap function:
_start:
    // The Raspberry Pi 3 B+ contains four Cortex-A53 cores. This code ensures that only core 0 executes the kernel
    // initialization.
    mrs x0, mpidr_el1 // Reads the Multiprocessor Affinity Register into the general-purpose register x0.
    and x0, x0, #3 // Bitwise AND performs x0 = x0 & 0x3 - extracts the core ID from the low two affinity bits on this Pi.
    cbnz x0, park // Compare and Branch if Non-Zero - which sends every other core to the park routine.

    // Initializing the stack pointer the value of __stack_top is defined in the linker script.
    ldr x0, =__stack_top
    mov sp, x0

    // Clear zero-initialized globals before entering C. __bss_start and __bss_end are defined in the linker script.
    ldr x0, =__bss_start
    ldr x1, =__bss_end
1:
    // Clear BSS in 8-byte stores; the linker aligns both boundaries to 8 bytes.
    cmp x0, x1 // Compare the current address (x0) against the BSS end address (x1).
    b.hs 2f // Exit the loop if x0 >= x1 (unsigned comparison). Branch to the nearest forward label 2.
    str xzr, [x0], #8 // Store 8 zero bytes at the address in x0, then increment x0 by 8.
    b 1b // Repeat the loop by branching (jumping) to the nearest backward label 1.
2:
    // Enter the C kernel
    bl kernel_main

#if MM_RUNNING_IN_QEMU
    // FIXME: This flag is a bit of a hack. I need to think of a better way to do this.
    //        There should be a function that shutsdown the kernel I guess.

    // AArch64 semihosting SYS_EXIT: x1 points to {reason, exit status}.
    // Only enabled for QEMU builds launched with semihosting support.
    sub sp, sp, #16
    ldr x0, =0x20026 // ADP_Stopped_ApplicationExit
    stp x0, xzr, [sp] // Exit status 0 (success).
    mov x1, sp
    mov x0, #0x18 // SYS_EXIT
    hlt #0xf000
    add sp, sp, #16 // Fall back to parking if the call returns.
#endif

park:
    // WFE (Wait For Event) can suspend execution until an event occurs.
    // If an event is already pending, it returns immediately; the loop waits again.
    wfe
    b park

// Sets the size of _start in the ELF symbol table:
.size _start, . - _start
