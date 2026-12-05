ASM = nasm
CC  = gcc
LD  = ld

ASMFLAGS = -f elf32
CFLAGS   = -m32 -ffreestanding -fno-pie -O2 -Wall -Wextra -fno-exceptions \
           -fno-stack-protector -nostdlib -nostdinc
LDFLAGS  = -m elf_i386 -T linker.ld -nostdlib

KERNEL  = 539kernel.bin
ISO     = 539kernel.iso
OBJECTS = boot/boot.o kernel/kernel.o modules/keyboard.o modules/terminal.o
HEADERS = $(wildcard include/*.h)

QEMU = qemu-system-i386

# Build the kernel binary (default)
all: $(KERNEL)

$(KERNEL): $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(ASM) $(ASMFLAGS) $< -o $@

# Boot the kernel in QEMU
run: $(KERNEL)
	$(QEMU) -kernel $(KERNEL)

# Boot paused and wait for GDB on localhost:1234
debug: $(KERNEL)
	$(QEMU) -kernel $(KERNEL) -s -S &
	gdb $(KERNEL) -ex "target remote localhost:1234" -ex "break kernel_main" -ex "continue"

# Bootable GRUB ISO (needs grub-pc-bin and xorriso)
iso: $(ISO)

$(ISO): $(KERNEL) boot/grub/grub.cfg
	mkdir -p isodir/boot/grub
	cp $(KERNEL) isodir/boot/$(KERNEL)
	cp boot/grub/grub.cfg isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) isodir

run-iso: $(ISO)
	$(QEMU) -cdrom $(ISO)

clean:
	rm -rf $(OBJECTS) $(KERNEL) $(ISO) isodir

.PHONY: all run debug iso run-iso clean
