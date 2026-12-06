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

static const char keymap_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0
};

static volatile char buf[BUF_SIZE];
static volatile int head = 0;
static volatile int tail = 0;

static volatile int shift_l = 0, shift_r = 0, ctrl = 0, caps = 0, ext = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static void push(char c) {
    int next = (head + 1) % BUF_SIZE;
    if (next != tail) {
        buf[head] = c;
        head = next;
    }
}

static void keyboard_callback(struct regs *r) {
    (void)r;

    uint8_t status = inb(KBD_STATUS);
    if (!(status & 0x01) || (status & 0x20)) {
        pic_eoi(1);
        return;
    }

    uint8_t sc = inb(KBD_DATA);
    if (sc == 0xE0) {
        ext = 1;
        pic_eoi(1);
        return;
    }

    int release = sc & 0x80;
    sc &= 0x7F;

    if (ext) {
        ext = 0;
        if (!release) {
            char c = 0;
            switch (sc) {
                case 0x48:
                    c = KEY_UP;
                    break;
                case 0x50:
                    c = KEY_DOWN;
                    break;
                case 0x4B:
                    c = KEY_LEFT;
                    break;
                case 0x4D:
                    c = KEY_RIGHT;
                    break;
                case 0x47:
                    c = KEY_HOME;
                    break;
                case 0x4F:
                    c = KEY_END;
                    break;
                case 0x53:
                    c = KEY_DEL;
                    break;
                default: break;
            }
            if (c) push(c);
        }
        pic_eoi(1);
        return;
    }

    if (sc == 0x2A) {
        shift_l = !release;
        pic_eoi(1);
        return;
    }
    if (sc == 0x36) {
        shift_r = !release;
        pic_eoi(1);
        return;
    }
    if (sc == 0x1D) {
        ctrl = !release;
        pic_eoi(1);
        return;
    }
    if (sc == 0x3A) {
        if (!release)
            caps = !caps;
        pic_eoi(1);
        return;
    }

    if (release) {
        pic_eoi(1);
        return;
    }

    int shift = shift_l || shift_r;
    char c = shift ? keymap_shift[sc] : keymap[sc];

    if (caps) {
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        else if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
    }

    if (ctrl) {
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 1);
        else if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 1);
    }

    if (c)
        push(c);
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
