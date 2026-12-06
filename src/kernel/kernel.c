#include "../cpu/gdt.h"
#include "../cpu/idt.h"
#include "../drivers/pic.h"
#include "../drivers/pit.h"
#include "../drivers/keyboard.h"
#include "../drivers/mouse.h"
#include "../drivers/vga.h"
#include "../drivers/vbe.h"
#include "../mm/kheap.h"
#include "../boot/splash/splash.h"

void desktop_init(void);
void desktop_run(void);

void panic(const char *msg) {
    vga_set_color(0x0C);
    vga_print("\nPANIC: ");
    vga_print(msg);
    vga_print("\n");
    for (;;)
        __asm__ volatile ("hlt");
}

void kernel_main(uint32_t mb_info) {
    vga_init();
    gdt_init();
    idt_init();
    pic_remap();
    pit_init(100);
    keyboard_init();
    kheap_init();
    vbe_init(mb_info);
    mouse_init();

    __asm__ volatile ("sti");

    splash_run();

    desktop_init();
    desktop_run();
}
