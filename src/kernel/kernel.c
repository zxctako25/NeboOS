#include "../cpu/gdt.h"
#include "../cpu/idt.h"
#include "../drivers/pic.h"
#include "../drivers/pit.h"
#include "../drivers/keyboard.h"
#include "../drivers/vga.h"
#include "../mm/kheap.h"
#include "../shell/shell.h"

extern uint32_t end;

void panic(const char *msg) {
    vga_set_color(0x0C);
    vga_print("\nPANIC: ");
    vga_print(msg);
    vga_print("\n");
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

void kernel_main(void) {
    vga_init();
    gdt_init();
    idt_init();
    pic_remap();
    pit_init(100);
    keyboard_init();
    kheap_init();

    vga_set_color(0x0F);
    vga_print("NeboOS Booting...\n");
    vga_print("GDT + IDT + PIC ready\n");
    vga_print("PIT 100Hz, keyboard enabled\n");
    vga_print("Heap initialized at 0x");
    vga_print_uint((uint32_t)&end);
    vga_print("\n\n");

    __asm__ volatile ("sti");

    shell_init();
    shell_run();
}
