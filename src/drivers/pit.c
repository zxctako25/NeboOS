#include "pit.h"
#include "pic.h"
#include "../cpu/isr.h"

#define PIT_FREQ 1193182
#define PIT_CMD 0x43
#define PIT_DATA 0x40

static volatile uint32_t ticks = 0;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static void pit_callback(struct regs *r) {
    (void)r;
    ticks++;
    pic_eoi(0);
}

void pit_init(uint32_t hz) {
    uint32_t div = PIT_FREQ / hz;
    outb(PIT_CMD, 0x36);
    outb(PIT_DATA, (uint8_t)(div & 0xFF));
    outb(PIT_DATA, (uint8_t)((div >> 8) & 0xFF));
    isr_register(32, pit_callback);
    pic_unmask(0);   // без этого таймер не работает, и hlt в цикле спит вечно
}

uint32_t pit_ticks(void) {
    return ticks;
}
