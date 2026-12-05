#ifndef VGA_H
#define VGA_H

#include <stdint.h>

void vga_init(void);
void vga_clear(void);
void vga_putchar(char c);
void vga_print(const char *str);
void vga_print_uint(uint32_t v);
void vga_set_color(uint8_t color);
void vga_backspace(void);

#endif
