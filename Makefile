kernel.elf: kernel.ld entry.S trap.S main.c
	riscv64-elf-gcc -march=rv64gc -mabi=lp64d -mcmodel=medany \
  -ffreestanding -nostdlib -Wall -g \
  -T kernel.ld -o kernel.elf entry.S trap.S main.c

run: kernel.elf
	qemu-system-riscv64 -machine virt -bios none -kernel kernel.elf -nographic


