#ifndef KERNEL_H
#define KERNEL_H

#include "types.h"
#include "io.h"
#include "keyboard.h"
#include "terminal.h"

// Shell
void process_command(void);
void exit_kernel(void);

// Entry point, called from boot.asm
void kernel_main(void);

// Freestanding string helpers
size_t strlen(const char* str);
int strcmp(const char* s1, const char* s2);

#endif // KERNEL_H
