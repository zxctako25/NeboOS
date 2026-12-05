#include "idt.h"
#include "isr.h"
#include <stdint.h>

struct idt_entry {
    uint16_t base_low;
    uint16_t sel;
    uint8_t always0;
    uint8_t flags;
    uint16_t base_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr ip;

extern void idt_load(uint32_t);
extern uint32_t isr_stub_table[];

static void idt_set(int i, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[i].base_low = base & 0xFFFF;
    idt[i].base_high = (base >> 16) & 0xFFFF;
    idt[i].sel = sel;
    idt[i].always0 = 0;
    idt[i].flags = flags;
}

void idt_init(void) {
    ip.limit = sizeof(idt) - 1;
    ip.base = (uint32_t)&idt;

    for (int i = 0; i < 256; i++) {
        uint32_t base = isr_stub_table[i < 34 ? i : 33];
        idt_set(i, base, 0x08, 0x8E);
    }

    idt_load((uint32_t)&ip);
}
