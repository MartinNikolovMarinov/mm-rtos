// C declaration: u64 asm_add(u64 a, u64 b);
// AArch64 calling convention: a arrives in x0, b in x1.
.text
.balign 4
.global asm_add
.type asm_add, %function
asm_add:
    add x0, x0, x1 // x0 = a + b; x0 also holds the return value.
    ret            // Return to the address in x30 (the link register).
.size asm_add, . - asm_add

// This leaf function calls no other functions and needs no stack frame.
// Unsigned 64-bit addition wraps modulo 2^64 on overflow.
.section .note.GNU-stack, "", %progbits
