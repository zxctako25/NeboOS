#include "vbe.h"
#include "../mm/kheap.h"

static uint32_t *vram = 0;
static uint32_t *backbuffer = 0;
static uint32_t width = 0;
static uint32_t height = 0;
static uint32_t pitch = 0;
static uint32_t back_pitch = 0;

void vbe_init(uint32_t mb_info_ptr) {
    uint8_t *mb = (uint8_t*)mb_info_ptr;
    uint32_t flags = *(uint32_t*)(mb + 0);

    if (flags & (1 << 12)) {
        uint32_t fb_addr_low = *(uint32_t*)(mb + 88);
        uint32_t fb_pitch = *(uint32_t*)(mb + 96);
        uint32_t fb_width = *(uint32_t*)(mb + 100);
        uint32_t fb_height = *(uint32_t*)(mb + 104);

        vram = (uint32_t*)fb_addr_low;
        width = fb_width;
        height = fb_height;
        pitch = fb_pitch;
    } else {
        vram = (uint32_t*)0xFD000000;
        width = 1024;
        height = 768;
        pitch = 1024 * 4;
    }

    back_pitch = width * 4;
    backbuffer = (uint32_t*)kmalloc(back_pitch * height);
}

int vbe_get_width(void) { return width; }
int vbe_get_height(void) { return height; }

void vbe_put_pixel(int x, int y, uint32_t color) {
    if (!backbuffer) return;
    if (x < 0 || x >= (int)width || y < 0 || y >= (int)height) return;
    uint32_t *loc = (uint32_t*)((uint8_t*)backbuffer + y * back_pitch + x * 4);
    *loc = color;
}

void vbe_fill_rect(int x, int y, int w, int h, uint32_t color) {
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            vbe_put_pixel(i, j, color);
        }
    }
}

void vbe_clear(uint32_t color) {
    vbe_fill_rect(0, 0, width, height, color);
}

void vbe_swap_buffers(void) {
    if (!backbuffer) return;
    for (uint32_t y = 0; y < height; y++) {
        uint32_t *src = (uint32_t*)((uint8_t*)backbuffer + y * back_pitch);
        uint32_t *dst = (uint32_t*)((uint8_t*)vram + y * pitch);
        for (uint32_t x = 0; x < width; x++) {
            dst[x] = src[x];
        }
    }
}
