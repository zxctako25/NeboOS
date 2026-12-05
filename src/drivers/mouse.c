#include "mouse.h"
#include "pic.h"
#include "vbe.h"

#define PS2_DATA   0x60
#define PS2_STATUS 0x64
#define PS2_CMD    0x64

uint32_t dbg_count = 0, dbg_last = 0, dbg_status = 0, dbg_ack1 = 0, dbg_ack2 = 0;
uint32_t dbg_p0 = 0, dbg_p1 = 0, dbg_p2 = 0;
uint32_t dbg_pkts = 0, dbg_drop = 0, dbg_ovf = 0;

static int mouse_x = 512;
static int mouse_y = 384;
static int left_btn = 0;
static int right_btn = 0;

static uint8_t packet[3];
static int cycle = 0;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static void wait_write(void) {
    for (int i = 0; i < 100000; i++) {
        if (!(inb(PS2_STATUS) & 0x02)) {
            return;
        }
    }
}

static int wait_read(void) {
    for (int i = 0; i < 100000; i++) {
        if (inb(PS2_STATUS) & 0x01) {
            return 1;
        }
    }
    return 0;
}

static void mouse_write(uint8_t cmd) {
    wait_write();
    outb(PS2_CMD, 0xD4);
    wait_write();
    outb(PS2_DATA, cmd);
}

static uint8_t mouse_read(void) {
    if (!wait_read()) {
        return 0;
    }
    return inb(PS2_DATA);
}

static void process_byte(uint8_t data) {
    if (cycle == 0 && !(data & 0x08)) {
        dbg_drop++;
        return;   // рассинхрон, ждём первый байт пакета
    }

    packet[cycle++] = data;
    if (cycle < 3) {
        return;
    }
    cycle = 0;

    uint8_t flags = packet[0];
    dbg_p0 = packet[0];
    dbg_p1 = packet[1];
    dbg_p2 = packet[2];
    dbg_pkts++;

    if (flags & 0xC0) {
        dbg_ovf++;
        return;   // переполнение
    }

    int dx = packet[1];
    int dy = packet[2];
    if (flags & 0x10) dx -= 256;
    if (flags & 0x20) dy -= 256;

    mouse_x += dx;
    mouse_y -= dy;

    int w = vbe_get_width();
    int h = vbe_get_height();
    if (mouse_x < 0) mouse_x = 0;
    if (mouse_y < 0) mouse_y = 0;
    if (w > 0 && mouse_x >= w) mouse_x = w - 1;
    if (h > 0 && mouse_y >= h) mouse_y = h - 1;

    left_btn  = flags & 0x01;
    right_btn = (flags >> 1) & 0x01;
}

void mouse_init(void) {
    cycle = 0;

    int w = vbe_get_width();
    int h = vbe_get_height();
    if (w > 0 && h > 0) {
        mouse_x = w / 2;
        mouse_y = h / 2;
    }

    while (inb(PS2_STATUS) & 0x01) {
        inb(PS2_DATA);
    }

    wait_write();
    outb(PS2_CMD, 0xA8);                 // включить второй порт

    wait_write();
    outb(PS2_CMD, 0x20);
    uint8_t status = mouse_read();
    status &= ~0x02;                     // IRQ12 выключен, работаем опросом
    status &= ~0x20;                     // clock мыши включён
    wait_write();
    outb(PS2_CMD, 0x60);
    wait_write();
    outb(PS2_DATA, status);

    mouse_write(0xF6);
    dbg_ack1 = mouse_read();
    mouse_write(0xF4);
    dbg_ack2 = mouse_read();
}

void mouse_poll(void) {
    dbg_status = inb(PS2_STATUS);
    for (int n = 0; n < 64; n++) {
        uint8_t st = inb(PS2_STATUS);
        if (!(st & 0x01)) {
            break;
        }
        if (!(st & 0x20)) {
            break;                       // байт клавиатуры, не трогаем
        }
        uint8_t d = inb(PS2_DATA);
        dbg_count++;
        dbg_last = d;
        process_byte(d);
    }
}

int mouse_get_x(void) { return mouse_x; }
int mouse_get_y(void) { return mouse_y; }
int mouse_get_left_click(void) { return left_btn; }
int mouse_get_right_click(void) { return right_btn; }
