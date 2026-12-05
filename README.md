Boot tinyOS on QEMU and add print toolkit (M0 + M1)

## M0:Boot tinyOS on Qemu
Bare-metal boot on QEMU's RISC-V virt machine, no firmware
- kernel.ld: kernel layout from 0x80000000 with a 4 KB stack
- entry.S: set up the stack, call kmain, spin if it returns
- Makefile: build kernel.elf and run it in QEMU

## M1: Print toolkit over the UART at 0x10000000

- putc: poll the status register until ready, then send a byte
- sendToScreen: print a string
- sendNumberToScreen: print an integer in decimal
- panic: print an error message and halt

## M2: Trap handling

tinyOS catches a trap, reports why and where it happened, and returns to the interrupted code.

- **CSR helpers:** small inline-assembly functions to read and write the CPU's control registers (`mcause`, `mepc`, `mtvec`).
- **`trap.S`:** the trap entry point. Saves the 16 temporary registers on the stack, calls the C handler, restores them, and returns with `mret`.
- **`trapHandler`:** reads the trap cause (`mcause`) and location (`mepc`) and prints them. For an `ecall`, it moves `mepc` forward 4 bytes so execution resumes after the instruction; any other cause panics.
- **Setup:** `kmain` writes the address of `trapEntry` into `mtvec`, then triggers a trap on purpose with `ecall`.

Output:

    Trap caused by: 11
    Value of mepc is: 2147483912
    Back from trap, hurray!

## M3: Add timer interrupts

Set the CLINT alarm (mtimecmp) one second ahead, enable
timer interrupts in mie and globally in mstatus, and handle
the timer cause in trapHandler by printing a tick and
setting the next alarm. panic now disables interrupts first.


## Hexadecimal


bit 0 -> 2^0 -> 1   = 0x01
bit 1 -> 2^1 -> 2   = 0x02
bit 2 -> 2^2 -> 4   = 0x04
bit 3 -> 2^3 -> 8   = 0x08
bit 4 -> 2^4 -> 16   = 0x10
bit 5 -> 2^5 -> 32   = 0x20
bit 6 -> 2^6 -> 64   = 0x40
bit 7 -> 2^7 -> 128   = 0x80
