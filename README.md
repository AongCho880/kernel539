# 🖥️ 539kernel

A small **32-bit x86 kernel** written from scratch in **C and x86 Assembly**. It boots with any Multiboot-compliant bootloader (or straight from QEMU), drives the **VGA text-mode display** directly, reads the **PS/2 keyboard** through I/O ports, and runs a tiny interactive **command-line shell**. There is no operating system underneath and no standard library.

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="539kernel demo: shell commands, colors, Shift/Caps Lock and scrollback" width="720">
</p>

---

## ✨ Features

- **Multiboot boot:** an assembly entry point (`boot.asm`) with a Multiboot header, its own 16 KB stack, and a jump into C.
- **VGA text-mode driver:** writes characters straight to video memory at `0xB8000` (80×25, 16 colors). The blinking hardware cursor is moved through the CRT controller ports.
- **Scrollback history:** a 256-line ring buffer; **Up/Down arrows** scroll through past output, and typing jumps back to the prompt.
- **PS/2 keyboard driver:** reads scancodes from ports `0x60`/`0x64` and translates them to ASCII (US layout), with **Shift**, **Caps Lock**, Backspace and extended (`0xE0`) keys.
- **Interactive shell:** a line editor with Backspace, plus a command dispatcher.
- **Colored text:** cycle through the 16 VGA foreground colors.
- **Freestanding C:** no libc. The kernel defines its own `stdint`-style types, `strlen`/`strcmp`, and inline `inb`/`outb` port I/O.

### Shell commands

| Command | Description |
|---|---|
| `help` | List available commands |
| `about` | Show kernel version and features |
| `clear` | Clear the screen and history (keeps the current color) |
| `color` | Cycle through the 15 visible text colors |
| `exit` | Halt the CPU (`hlt`) |

## 📸 Screenshots

| Boot | `help` and `about` |
|---|---|
| ![Boot screen](docs/screenshots/boot.png) | ![help and about commands](docs/screenshots/help-about.png) |

| `color` and Shift / Caps Lock | Unknown command |
|---|---|
| ![Colors and Shift/Caps Lock](docs/screenshots/color.png) | ![Unknown command](docs/screenshots/unknown.png) |

## 🏗️ How It Works

```mermaid
flowchart TD
    Q["QEMU / GRUB<br/>(Multiboot loader)"] -->|"loads ELF at 1 MiB,<br/>finds header in .multiboot"| S["_start (boot/boot.asm)<br/>cli · set up 16 KB stack"]
    S -->|call| K["kernel_main() (kernel/kernel.c)"]
    K --> T["terminal_initialize()<br/>clear VGA buffer"]
    K --> L{{"Main loop:<br/>poll keyboard status port 0x64"}}
    L -->|key ready| KB["keyboard_handler()<br/>read scancode from 0x60 → ASCII"]
    KB -->|"Shift / Caps Lock"| M["update modifier state"]
    KB -->|"↑ / ↓"| H["scroll history view"]
    KB -->|printable| B["append to command buffer<br/>+ echo to screen"]
    KB -->|Enter| P["process_command()<br/>help · about · clear · color · exit"]
    B --> V[("VGA text memory<br/>0xB8000")]
    P --> V
    H --> V
    L -.-> L
```

**Boot.** `linker.ld` places the kernel at the conventional **1 MiB** mark and puts the `.multiboot` section first, so the bootloader can find the magic number `0x1BADB002`. `_start` disables interrupts, points `esp` at a 16 KB stack reserved in `.bss`, and calls `kernel_main`.

**Display.** In VGA text mode each screen cell is a 16-bit value: the low byte is the ASCII character and the high byte is the color (4 bits foreground, 4 bits background). The terminal module stores every line in a 256-line **ring buffer**. Characters are written to both the history and the memory-mapped buffer at `0xB8000`. When output passes the bottom of the screen, or the user scrolls, the visible 25 lines are redrawn from history. The blinking cursor is positioned by writing its offset to the VGA CRT controller (ports `0x3D4`/`0x3D5`).

**Keyboard.** The kernel doesn't set up interrupts yet, so it **polls** the PS/2 controller instead: when bit 0 of status port `0x64` is set, a scancode is waiting on port `0x60`. Release codes (high bit set) are used to track Shift. `0xE0`-prefixed codes are the extended keys, such as the arrows. Two lookup tables (normal and shifted) map scancodes to ASCII, and Caps Lock only affects letters, just like a real keyboard.

**Freestanding build.** The C code is compiled with `-ffreestanding -nostdlib -nostdinc -fno-stack-protector`, so there is no runtime or standard library. Everything the kernel needs is implemented in the repo.

## 📁 Project Structure

```
boot/boot.asm          # Multiboot header + _start entry point + stack
boot/grub/grub.cfg     # GRUB menu entry used by `make iso`
kernel/kernel.c        # kernel_main, shell loop, command processing, string helpers
modules/terminal.c     # VGA driver: colors, hardware cursor, scrollback ring buffer
modules/keyboard.c     # PS/2 keyboard: scancode → ASCII, Shift, Caps Lock, arrows
include/               # kernel.h, terminal.h, keyboard.h, io.h (inb/outb), types.h
linker.ld              # Memory layout (load at 1 MiB, section order)
Makefile               # build, run, debug, iso targets
setup_539kernel.sh     # Installs the toolchain on Debian/Ubuntu/WSL
```

## 🚀 Build & Run

### Prerequisites (Debian/Ubuntu or WSL)

```bash
./setup_539kernel.sh
# or manually:
sudo apt install build-essential gcc-multilib nasm qemu-system-x86 grub-pc-bin xorriso gdb
```

`gcc-multilib` lets the host GCC produce 32-bit (`-m32`) objects. On macOS, use an `i686-elf` cross-compiler instead (for example `brew install i686-elf-gcc nasm qemu`) and set `CC`/`LD` in the Makefile.

### Build and boot

```bash
git clone https://github.com/AongCho880/kernel539.git
cd kernel539
make run
```

| Command | What it does |
|---|---|
| `make` | Build `539kernel.bin` |
| `make run` | Boot the kernel in QEMU (`qemu-system-i386 -kernel 539kernel.bin`) |
| `make debug` | Boot paused, attach GDB on `localhost:1234` and break at `kernel_main` |
| `make iso` | Build a bootable GRUB image, `539kernel.iso` |
| `make run-iso` | Boot the ISO in QEMU (you can also write it to a USB stick or load it in VirtualBox) |
| `make clean` | Remove build output |

QEMU can load a Multiboot kernel directly with `-kernel`, so `make run` needs no bootloader or disk image. `make iso` packages the same kernel with GRUB so it boots like a real OS.

## 🧰 Tech Stack

**Languages:** C (freestanding), x86 Assembly (NASM, Intel syntax)  
**Toolchain:** GCC (`-m32`), GNU ld (custom linker script), NASM, Make  
**Platform:** i386 (32-bit protected mode), Multiboot 1, VGA text mode, PS/2 keyboard  
**Tools:** QEMU, GDB, GRUB (`grub-mkrescue`)

## 🗺️ Roadmap

- [x] Scrollback history with Up/Down arrows
- [x] Hardware cursor that follows the prompt
- [x] Shift / Caps Lock support
- [x] Bootable ISO with GRUB (`grub-mkrescue`)
- [ ] Interrupt-driven keyboard (GDT, IDT, PIC remapping, IRQ1 handler)
- [ ] Command history (recall previous commands)
- [ ] Physical memory manager and paging

## 📚 References

- [OSDev Wiki: Bare Bones](https://wiki.osdev.org/Bare_Bones)
- [Multiboot Specification](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
- [OSDev Wiki: Text Mode](https://wiki.osdev.org/Text_Mode) · [PS/2 Keyboard](https://wiki.osdev.org/PS/2_Keyboard)

## 👤 Author

**Aong Cho**: [GitHub @AongCho880](https://github.com/AongCho880)
