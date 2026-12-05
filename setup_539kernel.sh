#!/bin/bash
# Installs the toolchain needed to build and run 539kernel (Debian/Ubuntu/WSL).
set -e

echo "Installing 539kernel build tools..."
sudo apt update
sudo apt install -y \
    build-essential \
    gcc-multilib \
    nasm \
    qemu-system-x86 \
    grub-pc-bin \
    grub-common \
    xorriso \
    gdb

echo
echo "Done. From the project folder you can now run:"
echo "  make          # build 539kernel.bin"
echo "  make run      # boot it in QEMU"
echo "  make iso      # build a bootable GRUB ISO"
echo "  make debug    # boot paused and attach GDB"
