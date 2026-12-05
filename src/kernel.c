#define VGA_ADDRESS 0xB8000
#define WHITE_ON_BLACK 0x0F

static int cursor = 0;

static void putchar(char c) {
    volatile char *vga = (volatile char*)VGA_ADDRESS;
    vga[cursor * 2] = c;
    vga[cursor * 2 + 1] = WHITE_ON_BLACK;
    cursor++;
}

static void print(const char *str) {
    while (*str) putchar(*str++);
}

void kernel_main(void) {
    print("Hello from my tiny OS!");
    for (;;) __asm__ volatile ("hlt");
}
