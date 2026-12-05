#include "../include/terminal.h"
#include "../include/io.h"

/*
 * VGA text-mode terminal with scrollback.
 *
 * Every line ever written is stored in `history`, a ring buffer of
 * MAX_BUFFER_LINES rows. `cursor_line` is the absolute number of the line
 * being written. The screen shows the 25 lines ending at the cursor line,
 * or older lines when the user has scrolled back (`scroll_offset` > 0).
 */

static uint16_t* const VGA_MEMORY = (uint16_t*)0xB8000;

// VGA CRT controller ports, used to move the blinking hardware cursor
#define VGA_CRTC_INDEX 0x3D4
#define VGA_CRTC_DATA  0x3D5

static uint16_t history[MAX_BUFFER_LINES][VGA_WIDTH];
static size_t cursor_line;      // Absolute line number of the cursor
static size_t cursor_column;
static size_t scroll_offset;    // How many lines the view is scrolled back
static uint8_t terminal_color;

uint16_t make_vgaentry(char c, uint8_t color) {
    return (uint16_t)(uint8_t)c | (uint16_t)color << 8;
}

uint8_t make_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

static uint16_t* history_row(size_t line) {
    return history[line % MAX_BUFFER_LINES];
}

static void clear_row(size_t line) {
    uint16_t* row = history_row(line);
    for (size_t x = 0; x < VGA_WIDTH; x++)
        row[x] = make_vgaentry(' ', terminal_color);
}

// First history line shown at the top of the screen
static size_t top_line(void) {
    size_t bottom_top = cursor_line >= VGA_HEIGHT ? cursor_line - (VGA_HEIGHT - 1) : 0;
    return bottom_top - scroll_offset;
}

static void update_cursor(void) {
    size_t top = top_line();
    uint16_t pos;

    if (cursor_line >= top && cursor_line < top + VGA_HEIGHT)
        pos = (uint16_t)((cursor_line - top) * VGA_WIDTH + cursor_column);
    else
        pos = VGA_WIDTH * VGA_HEIGHT;   // Off-screen: hides the cursor while scrolled back

    outb(VGA_CRTC_INDEX, 0x0F);
    outb(VGA_CRTC_DATA, (uint8_t)(pos & 0xFF));
    outb(VGA_CRTC_INDEX, 0x0E);
    outb(VGA_CRTC_DATA, (uint8_t)((pos >> 8) & 0xFF));
}

// Copy the visible part of the history into video memory
static void redraw(void) {
    size_t top = top_line();
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        size_t line = top + y;
        uint16_t* row = history_row(line);
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[y * VGA_WIDTH + x] = line <= cursor_line
                ? row[x]
                : make_vgaentry(' ', terminal_color);
        }
    }
    update_cursor();
}

// Lines that can still be shown by scrolling back
static size_t max_scroll(void) {
    if (cursor_line < VGA_HEIGHT)
        return 0;
    size_t available = cursor_line - (VGA_HEIGHT - 1);
    size_t kept = MAX_BUFFER_LINES - VGA_HEIGHT;   // Older lines were overwritten in the ring
    return available < kept ? available : kept;
}

void terminal_clear(void) {
    cursor_line = 0;
    cursor_column = 0;
    scroll_offset = 0;
    for (size_t y = 0; y < MAX_BUFFER_LINES; y++)
        clear_row(y);
    redraw();
}

void terminal_initialize(void) {
    terminal_color = make_color(VGA_WHITE, VGA_BLACK);
    terminal_clear();
}

void terminal_setcolor(uint8_t color) {
    terminal_color = color;
}

uint8_t terminal_getcolor(void) {
    return terminal_color;
}

void terminal_scroll_up(void) {
    if (scroll_offset < max_scroll()) {
        scroll_offset++;
        redraw();
    }
}

void terminal_scroll_down(void) {
    if (scroll_offset > 0) {
        scroll_offset--;
        redraw();
    }
}

static void new_line(void) {
    cursor_column = 0;
    cursor_line++;
    clear_row(cursor_line);
    // Redraw the whole screen only when the view has to move up
    if (cursor_line >= VGA_HEIGHT)
        redraw();
}

void terminal_putchar(char c) {
    // Typing or printing always jumps back to the latest output
    if (scroll_offset != 0) {
        scroll_offset = 0;
        redraw();
    }

    if (c == '\n') {
        new_line();
    } else if (c == '\b') {
        if (cursor_column > 0) {
            cursor_column--;
            history_row(cursor_line)[cursor_column] = make_vgaentry(' ', terminal_color);
            VGA_MEMORY[(cursor_line - top_line()) * VGA_WIDTH + cursor_column] =
                make_vgaentry(' ', terminal_color);
        }
    } else {
        uint16_t entry = make_vgaentry(c, terminal_color);
        history_row(cursor_line)[cursor_column] = entry;
        VGA_MEMORY[(cursor_line - top_line()) * VGA_WIDTH + cursor_column] = entry;
        if (++cursor_column == VGA_WIDTH)
            new_line();
    }
    update_cursor();
}

void terminal_writestring(const char* data) {
    for (size_t i = 0; data[i] != '\0'; i++)
        terminal_putchar(data[i]);
}

void terminal_writeint(int num) {
    char buffer[11];
    int i = 0;
    unsigned int value;

    if (num < 0) {
        terminal_putchar('-');
        value = (unsigned int)(-(num + 1)) + 1;   // Safe for INT_MIN
    } else {
        value = (unsigned int)num;
    }

    do {
        buffer[i++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);

    while (i > 0)
        terminal_putchar(buffer[--i]);
}

void terminal_writehex(uint32_t num) {
    const char hex_chars[] = "0123456789ABCDEF";
    terminal_putchar('0');
    terminal_putchar('x');
    for (int i = 7; i >= 0; i--)
        terminal_putchar(hex_chars[(num >> (i * 4)) & 0xF]);
}

void terminal_writechar(char c) {
    terminal_putchar(c);
}
