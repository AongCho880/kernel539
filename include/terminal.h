#ifndef TERMINAL_H
#define TERMINAL_H

#include "types.h"

#define VGA_WIDTH        80
#define VGA_HEIGHT       25
#define MAX_BUFFER_LINES 256   // Lines of scrollback history kept in memory

// VGA text mode color constants
enum vga_color {
    VGA_BLACK = 0,
    VGA_BLUE = 1,
    VGA_GREEN = 2,
    VGA_CYAN = 3,
    VGA_RED = 4,
    VGA_MAGENTA = 5,
    VGA_BROWN = 6,
    VGA_LIGHT_GREY = 7,
    VGA_DARK_GREY = 8,
    VGA_LIGHT_BLUE = 9,
    VGA_LIGHT_GREEN = 10,
    VGA_LIGHT_CYAN = 11,
    VGA_LIGHT_RED = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_LIGHT_BROWN = 14,
    VGA_WHITE = 15,
};

// Setup
void terminal_initialize(void);   // Reset everything (color back to white on black)
void terminal_clear(void);        // Clear screen and history, keep the current color
void terminal_setcolor(uint8_t color);
uint8_t terminal_getcolor(void);

// Output
void terminal_putchar(char c);    // Handles '\n' (new line) and '\b' (erase previous char)
void terminal_writestring(const char* data);
void terminal_writeint(int num);
void terminal_writehex(uint32_t num);
void terminal_writechar(char c);

// Scrollback (Up/Down arrow keys)
void terminal_scroll_up(void);    // Show older lines
void terminal_scroll_down(void);  // Show newer lines

// Color and VGA entry helpers
uint8_t make_color(enum vga_color fg, enum vga_color bg);
uint16_t make_vgaentry(char c, uint8_t color);

#endif /* TERMINAL_H */
