# 🖥️ 539kernel

A small **32-bit x86 kernel** written from scratch in **C and x86 Assembly**. It boots with any Multiboot-compliant bootloader (or straight from QEMU), drives the **VGA text-mode display** directly, reads the **PS/2 keyboard** through I/O ports, and runs a tiny interactive **command-line shell**. There is no operating system underneath and no standard library.

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="539kernel demo: typing help and about in the shell" width="720">
</p>

---

## ✨ Features

- **Multiboot boot:** an assembly entry point (`boot.asm`) with a Multiboot header, its own 16 KB stack, and a jump into C.
- **VGA text-mode driver:** writes characters straight to video memory at `0xB8000` (80×25, 16 colors).
- **PS/2 keyboard driver:** reads scancodes from ports `0x60`/`0x64` and translates them to ASCII (US layout).
- **Interactive shell:** a command buffer that echoes typed input, plus a command dispatcher.
- **Colored text:** cycle through the 16 VGA foreground colors.
- **Freestanding C:** no libc. The kernel defines its own `stdint`-style types, `strlen`/`strcmp`, and inline `inb`/`outb` port I/O.

### Shell commands

| Command | Description |
|---|---|
| `help` | List available commands |
| `about` | Show kernel version and features |
| `clear` | Clear the screen |
| `color` | Cycle the text color |
| `exit` | Halt the CPU (`hlt`) |

## 📸 Screenshots

| Boot | `help` and `about` |
|---|---|
| ![Boot screen](docs/screenshots/boot.png) | ![help and about commands](docs/screenshots/help-about.png) |

| Unknown command | `exit` (system halted) |
|---|---|
| ![Unknown command](docs/screenshots/unknown.png) | ![System halted](docs/screenshots/exit.png) |

## 🏗️ How It Works

```mermaid
flowchart TD
    Q["QEMU / GRUB<br/>(Multiboot loader)"] -->|"loads ELF at 1 MiB,<br/>finds header in .multiboot"| S["_start (boot/boot.asm)<br/>cli · set up 16 KB stack"]
    S -->|call| K["kernel_main() (kernel/kernel.c)"]
    K --> T["terminal_initialize()<br/>clear VGA buffer"]
    K --> L{{"Main loop:<br/>poll keyboard status port 0x64"}}
    L -->|key ready| KB["keyboard_handler()<br/>read scancode from 0x60 → ASCII"]
    KB -->|printable| B["append to command buffer<br/>+ echo to screen"]
    KB -->|Enter| P["process_command()<br/>help · about · clear · color · exit"]
    B --> V[("VGA text memory<br/>0xB8000")]
    P --> V
    L -.-> L
```

**Boot.** `linker.ld` places the kernel at the conventional **1 MiB** mark and puts the `.multiboot` section first, so the bootloader can find the magic number `0x1BADB002`. `_start` disables interrupts, points `esp` at a 16 KB stack reserved in `.bss`, and calls `kernel_main`.

**Display.** In VGA text mode each screen cell is a 16-bit value: the low byte is the ASCII character and the high byte is the color (4 bits foreground, 4 bits background). The terminal module writes these values directly into the memory-mapped buffer at `0xB8000` and keeps a line history so it can scroll.

**Keyboard.** The kernel doesn't set up interrupts yet, so it **polls** the PS/2 controller instead: when bit 0 of status port `0x64` is set, a scancode is waiting on port `0x60`. Key releases (high bit set) are ignored, and scancodes are mapped to ASCII with a lookup table.

**Freestanding build.** The C code is compiled with `-ffreestanding -nostdlib -nostdinc -fno-stack-protector`, so there is no runtime or standard library. Everything the kernel needs is implemented in the repo.

## 📁 Project Structure

```
boot/boot.asm          # Multiboot header + _start entry point + stack
kernel/kernel.c        # kernel_main, shell loop, command processing, string helpers
modules/terminal.c     # VGA text-mode driver (colors, cursor position, scrolling)
modules/keyboard.c     # PS/2 keyboard polling and scancode → ASCII
include/               # kernel.h, terminal.h, keyboard.h, types.h
linker.ld              # Memory layout (load at 1 MiB, section order)
Makefile               # nasm + gcc -m32 + ld -m elf_i386
setup_539kernel.sh     # Installs the toolchain on Debian/Ubuntu
```

## 🚀 Build & Run

### Prerequisites (Debian/Ubuntu or WSL)

```bash
sudo apt install build-essential gcc-multilib nasm qemu-system-x86
```

`gcc-multilib` lets the host GCC produce 32-bit (`-m32`) objects. On macOS, use an `i686-elf` cross-compiler instead (for example `brew install i686-elf-gcc nasm qemu`) and set `CC`/`LD` in the Makefile.

### Build and boot

```bash
git clone https://github.com/AongCho880/kernel539.git
cd kernel539
make                                   # produces 539kernel.bin
qemu-system-i386 -kernel 539kernel.bin # boot it
make clean                             # remove build files
```

QEMU can load a Multiboot kernel directly with `-kernel`, so you don't need a bootloader or disk image.

### Debugging with GDB

```bash
qemu-system-i386 -kernel 539kernel.bin -s -S &   # wait for debugger on :1234
gdb 539kernel.bin -ex "target remote :1234" -ex "break kernel_main" -ex "continue"
```

## 🧰 Tech Stack

**Languages:** C (freestanding), x86 Assembly (NASM, Intel syntax)  
**Toolchain:** GCC (`-m32`), GNU ld (custom linker script), NASM, Make  
**Platform:** i386 (32-bit protected mode), Multiboot 1, VGA text mode, PS/2 keyboard  
**Tools:** QEMU, GDB

## 🗺️ Roadmap

- [ ] Interrupt-driven keyboard (GDT, IDT, PIC remapping, IRQ1 handler)
- [ ] Hardware cursor that follows the prompt
- [ ] Shift / Caps Lock support
- [ ] Bootable ISO with GRUB (`grub-mkrescue`)
- [ ] Physical memory manager and paging

## 📚 References

- [OSDev Wiki: Bare Bones](https://wiki.osdev.org/Bare_Bones)
- [Multiboot Specification](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
- [OSDev Wiki: Text Mode](https://wiki.osdev.org/Text_Mode) · [PS/2 Keyboard](https://wiki.osdev.org/PS/2_Keyboard)

## 👤 Author

**Aong Cho**: [GitHub @AongCho880](https://github.com/AongCho880)
