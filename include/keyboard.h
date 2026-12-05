#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

// PS/2 controller ports
#define KEYBOARD_DATA_PORT   0x60
#define KEYBOARD_STATUS_PORT 0x64

// Size of the shell's command line buffer
#define SC_CMD_BUF_SIZE 256

// Command buffer (defined in kernel.c)
extern char cmd_buffer[SC_CMD_BUF_SIZE];
extern size_t cmd_buffer_pos;

// Reads one scancode from the keyboard and handles it
void keyboard_handler(void);

#endif // KEYBOARD_H
