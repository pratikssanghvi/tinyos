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

## M4: Add UART Interrupt Chain

TinyOS echos what ever you type in terminal using interrupts while kmain loops forever.

Setup(uartInterruptInit):Turn ON UART's data ready interrupt enable (IER bit 0). In Platform Level Interrupt Controller(PLIC), set UART's (source 10) priority above 0, and enable forwarding source 10 from PLIC to CPU(hart 0, machine mode). Lastly, in mie CSR, enable machine external interrupts (bit 11).

On each key press, the trap handler sees the cause 11 (external interrupt), claims the interrupt from the PLIC (by reading from PLIC's claim/complete register), reads the byte from UART's data register, echoes it (Enter's '\r' is echoed as '\r\n') and writes claim ID back to PLIC's claim/complete register to complete the interrupt. Till the time claim ID is not written back, the interrupt in PLIC for source 10 shows as 'in service' and will not forward other interrupt/key presses to cpu.


## M5:

### M5a: The Trap Path
Saving and Restoring a program (The Trap Frame)

Update the trap process where the trap.S now saves all the CPU registers (x1-x31) plus mepc in a fixed 256-byte frame, and passes the address to the trapHandler. Through the struct frame, then handler can read and update any register. Trap.S restores them from the frame before `mret`, so changes take effect when the program resumes. Tested by passing a value in a7 through `ecall` and changing it in the handler .

Aside: Enter now echoes as "\r\n" (2 charcters sent separately)

## Hexadecimal


bit 0 -> 2^0 -> 1   = 0x01
bit 1 -> 2^1 -> 2   = 0x02
bit 2 -> 2^2 -> 4   = 0x04
bit 3 -> 2^3 -> 8   = 0x08
bit 4 -> 2^4 -> 16   = 0x10
bit 5 -> 2^5 -> 32   = 0x20
bit 6 -> 2^6 -> 64   = 0x40
bit 7 -> 2^7 -> 128   = 0x80


## Documentation Types

For CPU architecture | RISC-V Privileged spec OR ARM Architecture Reference Manual

Interrupt Controller | PLIC spec OR GIC spec

Board map -> what is at which address | Device tree OR BCM2711 peripherals doc + device tree

Each device's registers and bits | 16550 UART datasheet OR PL011 UART datasheet
