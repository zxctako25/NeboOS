#include "shell.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/pit.h"
#include "../mm/kheap.h"

#define MAX_CMD_LEN 128

static void readline(char *buf, int max_len) {
    int i = 0;
    while (1) {
        char c = keyboard_getchar();

        if (c == '\n') {
            buf[i] = '\0';
            vga_putchar('\n');
            break;
        } else if (c == '\b') {
            if (i > 0) {
                i--;
                vga_backspace();
            }
        } else if (c >= 32 && c < 127) {
            if (i < max_len - 1) {
                buf[i++] = c;
                vga_putchar(c);
            }
        }
    }
}

static int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

static int strncmp(const char *s1, const char *s2, int n) {
    while (n && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return 0;
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

static void cmd_help(void) {
    vga_print("Available commands:\n");
    vga_print("  help    - show this message\n");
    vga_print("  clear   - clear the screen\n");
    vga_print("  ticks   - show PIT ticks\n");
    vga_print("  echo    - print arguments\n");
    vga_print("  memtest - test kmalloc/kfree\n");
    vga_print("  reboot  - reboot the system\n");
}

static void cmd_echo(const char *args) {
    vga_print(args);
    vga_putchar('\n');
}

static void cmd_memtest(void) {
    vga_print("Testing kmalloc...\n");

    char *a = (char*)kmalloc(128);
    char *b = (char*)kmalloc(256);

    if (!a || !b) {
        vga_print("Failed to allocate memory!\n");
        return;
    }

    vga_print("Allocated 128 bytes at: ");
    vga_print_uint((uint32_t)a);
    vga_putchar('\n');

    vga_print("Allocated 256 bytes at: ");
    vga_print_uint((uint32_t)b);
    vga_putchar('\n');

    a[0] = 'O'; a[1] = 'S'; a[2] = '\0';
    vga_print("Wrote to first block: ");
    vga_print(a);
    vga_putchar('\n');

    kfree(a);
    vga_print("Freed first block.\n");

    char *c = (char*)kmalloc(64);
    vga_print("Allocated 64 bytes at: ");
    vga_print_uint((uint32_t)c);
    vga_putchar('\n');
    vga_print("(Should equal the first address if merge worked)\n");

    kfree(b);
    kfree(c);
    vga_print("Done.\n");
}

static void cmd_reboot(void) {
    vga_print("Rebooting...\n");
    __asm__ volatile ("cli");
    uint8_t good = 0x02;
    while (good & 0x02) {
        __asm__ volatile ("inb $0x64, %0" : "=a"(good));
    }
    __asm__ volatile ("outb %0, %1" : : "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));
    for (;;) __asm__ volatile ("hlt");
}

void shell_init(void) {
    vga_print("NeboOS Shell v0.1\n");
    vga_print("Type 'help' for a list of commands.\n\n");
}

void shell_run(void) {
    char cmd[MAX_CMD_LEN];

    while (1) {
        vga_set_color(0x0A);
        vga_print("nebo> ");
        vga_set_color(0x0F);

        readline(cmd, MAX_CMD_LEN);

        if (cmd[0] == '\0') {
            continue;
        } else if (strcmp(cmd, "help") == 0) {
            cmd_help();
        } else if (strcmp(cmd, "clear") == 0) {
            vga_clear();
        } else if (strcmp(cmd, "ticks") == 0) {
            vga_print("Ticks: ");
            vga_print_uint(pit_ticks());
            vga_putchar('\n');
        } else if (strncmp(cmd, "echo ", 5) == 0) {
            cmd_echo(cmd + 5);
        } else if (strcmp(cmd, "memtest") == 0) {
            cmd_memtest();
        } else if (strcmp(cmd, "reboot") == 0) {
            cmd_reboot();
        } else {
            vga_print("Unknown command: ");
            vga_print(cmd);
            vga_putchar('\n');
        }
    }
}
