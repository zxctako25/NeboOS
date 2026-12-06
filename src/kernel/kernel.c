#include "../cpu/gdt.h"
#include "../cpu/idt.h"
#include "../drivers/pic.h"
#include "../drivers/pit.h"
#include "../drivers/keyboard.h"
#include "../drivers/mouse.h"
#include "../drivers/vga.h"
#include "../drivers/vbe.h"
#include "../drivers/font8x8.h"
#include "../mm/kheap.h"

extern uint32_t end;
extern uint32_t dbg_count, dbg_last, dbg_status, dbg_ack1, dbg_ack2;
extern uint32_t dbg_p0, dbg_p1, dbg_p2, dbg_pkts, dbg_drop, dbg_ovf;

void panic(const char *msg) {
    vga_set_color(0x0C);
    vga_print("\nPANIC: ");
    vga_print(msg);
    vga_print("\n");
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

static void hex(char *b, uint32_t v) {
    const char *d = "0123456789ABCDEF";
    for (int i = 0; i < 8; i++) {
        b[i] = d[(v >> (28 - 4 * i)) & 0xF];
    }
    b[8] = 0;
}

static void dbg_line(const char *name, uint32_t v, int y) {
    char b[9];
    hex(b, v);
    gfx_draw_string(name, 10, y, 0xFFFF00);
    gfx_draw_string(b, 90, y, 0xFFFF00);
}

static void draw_cursor(int x, int y) {
    for (int i = 0; i < 12; i++) {
        vbe_put_pixel(x + i, y + i, 0x000000);
    }
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < i; j++) {
            vbe_put_pixel(x + j, y + i, 0xFFFFFF);
        }
    }
    vbe_fill_rect(x, y, 10, 2, 0xFFFFFF);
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

    int sw = vbe_get_width();
    int sh = vbe_get_height();

    int win_x = 100;
    int win_y = 160;
    int win_w = 600;
    int win_h = 400;

    int is_dragging = 0;
    int drag_offset_x = 0;
    int drag_offset_y = 0;

    uint32_t frame = 0;

    while (1) {
        mouse_poll();
        frame++;

        int mx = mouse_get_x();
        int my = mouse_get_y();
        int click = mouse_get_left_click();

        if (click) {
            if (!is_dragging) {
                if (mx >= win_x && mx <= win_x + win_w && my >= win_y && my <= win_y + 30) {
                    is_dragging = 1;
                    drag_offset_x = mx - win_x;
                    drag_offset_y = my - win_y;
                }
            } else {
                win_x = mx - drag_offset_x;
                win_y = my - drag_offset_y;

                if (win_x < 0) win_x = 0;
                if (win_y < 0) win_y = 0;
                if (win_x + win_w > sw) win_x = sw - win_w;
                if (win_y + win_h > sh) win_y = sh - win_h;
            }
        } else {
            is_dragging = 0;
        }

        vbe_clear(0x008080);

        vbe_fill_rect(win_x + 5, win_y + 5, win_w, win_h, 0x404040);
        vbe_fill_rect(win_x, win_y, win_w, win_h, 0xC0C0C0);
        vbe_fill_rect(win_x, win_y, win_w, 30, 0x000080);

        gfx_draw_string("NeboOS Window System", win_x + 10, win_y + 10, 0xFFFFFF);
        gfx_draw_string("Hello, World! This is a real framebuffer.", win_x + 20, win_y + 50, 0x000000);
        gfx_draw_string("Try dragging this window by its title bar!", win_x + 20, win_y + 70, 0x000000);
        gfx_draw_string("[X]", win_x + win_w - 30, win_y + 10, 0xFFFFFF);

        vbe_fill_rect(0, sh - 48, sw, 48, 0x404040);
        gfx_draw_string("Start", 10, sh - 28, 0xFFFFFF);
        gfx_draw_string("12:00", sw - 64, sh - 28, 0xFFFFFF);

        dbg_line("ACK1",   dbg_ack1,   10);
        dbg_line("ACK2",   dbg_ack2,   20);
        dbg_line("COUNT",  dbg_count,  30);
        dbg_line("LAST",   dbg_last,   40);
        dbg_line("STATUS", dbg_status, 50);
        dbg_line("PKT0",   dbg_p0,     60);
        dbg_line("PKT1",   dbg_p1,     70);
        dbg_line("PKT2",   dbg_p2,     80);
        dbg_line("PKTS",   dbg_pkts,   90);
        dbg_line("DROP",   dbg_drop,  100);
        dbg_line("OVF",    dbg_ovf,   110);
        dbg_line("MX",     (uint32_t)mx, 120);
        dbg_line("MY",     (uint32_t)my, 130);
        dbg_line("FRAME",  frame,     140);

        draw_cursor(mx, my);

        vbe_swap_buffers();
    }
}
