command for running kernel.elf in qemu:
qemu-system-riscv64 -machine virt -bios none -kernel kernel.elf -device ramfb -display sdl -serial stdio -m 128M -device loader,file=doom1.wad,addr=0x86000000,force-raw=on

exclusive compilation command for stubs file:
riscv-none-elf-gcc -march=rv64gc -mabi=lp64d -ffreestanding -I../headers -I./doom -mcmodel=medany -c freondoom_stubs.c -o stubs

create kernel.elf using makefile:
make -f Makefile.freon kernel.elf

if any undefined refrences while using make, compile the files using this command:
riscv-none-elf-gcc -march=rv64gc -mabi=lp64d -ffreestanding -nostdlib -I../headers -I./doom -mcmodel=medany -c (filename).c -o (file)
