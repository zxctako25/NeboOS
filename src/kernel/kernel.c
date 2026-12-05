#include "../cpu/gdt.h"
#include "../cpu/idt.h"
#include "../drivers/pic.h"
#include "../drivers/pit.h"
#include "../drivers/keyboard.h"

#define VGA_ADDRESS 0xB8000
#define WHITE_ON_BLACK 0x0F

static int cursor = 0;

static void putchar(char c) {
    volatile char *vga = (volatile char*)VGA_ADDRESS;
    vga[cursor * 2] = c;
    vga[cursor * 2 + 1] = WHITE_ON_BLACK;
    cursor++;
}

static void print(const char *str) {
    while (*str) {
        putchar(*str++);
    }
}

static void print_uint(uint32_t v) {
    char buf[11];
    int i = 0;

    if (v == 0) {
        putchar('0');
        return;
    }

    while (v) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }

    while (i--) {
        putchar(buf[i]);
    }
}

void panic(const char *msg) {
    print("\nPANIC: ");
    print(msg);
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

void kernel_main(void) {
    gdt_init();
    idt_init();
    pic_remap();
    pit_init(100);
    keyboard_init();

    print("GDT + IDT + PIC ready\n");
    print("PIT 100Hz, keyboard enabled\n");
    print("Type something:\n");

    __asm__ volatile ("sti");

    for (;;) {
        char c = keyboard_getchar();

        if (c == '\n') {
            putchar('\n');
        } else if (c == '\b') {
            if (cursor > 0) {
                cursor--;
                volatile char *vga = (volatile char*)VGA_ADDRESS;
                vga[cursor * 2] = ' ';
                vga[cursor * 2 + 1] = WHITE_ON_BLACK;
            }
        } else {
            putchar(c);
        }
    }
}
