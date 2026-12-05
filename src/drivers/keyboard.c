#include "keyboard.h"
#include "pic.h"
#include "../cpu/isr.h"

#define KBD_DATA 0x60
#define KBD_STATUS 0x64
#define BUF_SIZE 256

static const char keymap[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0
};

static volatile char buf[BUF_SIZE];
static volatile int head = 0;
static volatile int tail = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static void keyboard_callback(struct regs *r) {
    (void)r;

    uint8_t status = inb(KBD_STATUS);
    if (!(status & 0x01) || (status & 0x20)) {   // нет данных или это данные мыши
        pic_eoi(1);
        return;
    }

    uint8_t sc = inb(KBD_DATA);

    if (sc & 0x80) {
        pic_eoi(1);
        return;
    }

    char c = keymap[sc];
    if (c) {
        int next = (head + 1) % BUF_SIZE;
        if (next != tail) {
            buf[head] = c;
            head = next;
        }
    }

    pic_eoi(1);
}

void keyboard_init(void) {
    isr_register(33, keyboard_callback);
    pic_unmask(1);
}

int keyboard_has_key(void) {
    return head != tail;
}

char keyboard_getchar(void) {
    while (head == tail) {
        __asm__ volatile ("hlt");
    }
    char c = buf[tail];
    tail = (tail + 1) % BUF_SIZE;
    return c;
}

