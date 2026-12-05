#include "../include/kernel.h"

/*
 * PS/2 keyboard driver (scancode set 1), polled from kernel_main.
 * Supports Shift, Caps Lock, Backspace, Enter and the Up/Down arrows
 * for scrolling through terminal history.
 */

// Scancodes (make codes; break code = make | 0x80)
#define SC_EXTENDED      0xE0
#define SC_BACKSPACE     0x0E
#define SC_ENTER         0x1C
#define SC_LEFT_SHIFT    0x2A
#define SC_RIGHT_SHIFT   0x36
#define SC_CAPS_LOCK     0x3A
#define SC_UP_ARROW      0x48
#define SC_DOWN_ARROW    0x50
#define SC_RELEASED      0x80

static const char scancode_normal[] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0,
    0, 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 0,
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' '
};

static const char scancode_shifted[] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 0,
    0, 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', 0,
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' '
};

static int shift_held = 0;
static int caps_lock = 0;
static int extended = 0;   // Previous byte was the 0xE0 prefix

static char translate(uint8_t scancode) {
    if (scancode >= sizeof(scancode_normal))
        return 0;

    char c = scancode_normal[scancode];
    int is_letter = c >= 'a' && c <= 'z';

    // Caps Lock only affects letters; Shift reverses it for letters
    int use_shift = is_letter ? (shift_held ^ caps_lock) : shift_held;
    return use_shift ? scancode_shifted[scancode] : c;
}

void keyboard_handler(void) {
    uint8_t scancode = inb(KEYBOARD_DATA_PORT);

    if (scancode == SC_EXTENDED) {
        extended = 1;
        return;
    }

    int released = scancode & SC_RELEASED;
    uint8_t key = scancode & ~SC_RELEASED;

    if (extended) {
        extended = 0;
        if (!released) {
            if (key == SC_UP_ARROW)   terminal_scroll_up();
            if (key == SC_DOWN_ARROW) terminal_scroll_down();
        }
        return;   // Ignore other extended keys (right Ctrl/Alt, Home, ...)
    }

    if (key == SC_LEFT_SHIFT || key == SC_RIGHT_SHIFT) {
        shift_held = !released;
        return;
    }

    if (released)
        return;

    switch (key) {
        case SC_CAPS_LOCK:
            caps_lock = !caps_lock;
            break;

        case SC_ENTER:
            process_command();
            break;

        case SC_BACKSPACE:
            if (cmd_buffer_pos > 0) {
                cmd_buffer_pos--;
                cmd_buffer[cmd_buffer_pos] = '\0';
                terminal_putchar('\b');
            }
            break;

        default: {
            char c = translate(key);
            if (c && cmd_buffer_pos < SC_CMD_BUF_SIZE - 1) {
                cmd_buffer[cmd_buffer_pos++] = c;
                terminal_putchar(c);
            }
        }
    }
}
