set -xue

QEMU=qemu-system-riscv32

# Path to clang and compiler flags
CC=clang
CFLAGS="-std=c11 -O2 -g3 -Wall -Wextra --target=riscv32-unknown-elf -fuse-ld=lld -fno-stack-protector -ffreestanding -nostdlib"
USERLAND=userland
OBJCOPY=llvm-objcopy

# Build the shell (application)
$CC $CFLAGS -Wl,-T ${USERLAND}/user.ld -Wl,-Map=${USERLAND}/shell.map -o ${USERLAND}/shell.elf ${USERLAND}/shell.c ${USERLAND}/user.c ${USERLAND}/common.c
$OBJCOPY --set-section-flags .bss=alloc,contents -O binary ${USERLAND}/shell.elf ${USERLAND}/shell.bin
$OBJCOPY -Ibinary -Oelf32-littleriscv ${USERLAND}/shell.bin ${USERLAND}/shell.bin.o

mv ${USERLAND}/shell.bin.o shell.bin.o

# Build the kernel
$CC $CFLAGS -Wl,-Tkernel.ld -Wl,-Map=kernel.map -o kernel.elf \
    kernel.c common.c kernel_utils.c process.c paging.c disk.c shell.bin.o

# Start QEMU
$QEMU -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
    -d unimp,guest_errors,int,cpu_reset -D qemu.log \
    -drive id=drive0,file=lorem.txt,format=raw,if=none \
    -device virtio-blk-device,drive=drive0,bus=virtio-mmio-bus.0 \
    -kernel kernel.elf