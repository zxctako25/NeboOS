#include "../cpu/gdt.h"
#include "../cpu/idt.h"
#include "../cpu/isr.h"
#include "../drivers/pic.h"

#define VGA_ADDRESS 0xB8000
#define WHITE_ON_BLACK 0x0F

static int cursor = 0;

static void putchar(char c) {
    volatile char *vga = (volatile char*)VGA_ADDRESS;
    vga[cursor * 2]     = c;
    vga[cursor * 2 + 1] = WHITE_ON_BLACK;
    cursor++;
}

static void print(const char *str) {
    while (*str) putchar(*str++);
}

void isr_handler(void) {
    print("\n[!] interrupt caught\n");
    for (;;) __asm__ volatile ("hlt");
}

void kernel_main(void) {
    gdt_init();
    idt_init();
    pic_remap();

    print("GDT + IDT + PIC ready\n");
    __asm__ volatile ("int $0x03");

    for (;;) __asm__ volatile ("hlt");
}
