#include "isr.h"
#include <stdint.h>

static isr_t handlers[256];

void isr_register(int n, isr_t h) {
    handlers[n] = h;
}

void isr_handler(struct regs *r) {
    if (r->int_no < 256 && handlers[r->int_no]) {
        handlers[r->int_no](r);
        return;
    }

    if (r->int_no >= 32) {
        return;
    }

    // Временно отключаем панику для отладки
    // extern void panic(const char *);
    // panic("unhandled interrupt");
}
