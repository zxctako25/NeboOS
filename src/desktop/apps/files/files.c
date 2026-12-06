#include "files.h"
#include "../../theme/theme.h"
#include "../../../drivers/vbe.h"

static void draw_folder(int x, int y) {
    vbe_fill_round_rect(x, y, 24, 10, 3, 0xD9962B);
    vbe_fill_round_rect(x, y + 6, 56, 38, 5, 0xF2B84B);
    vbe_fill_round_rect(x, y + 14, 56, 30, 5, 0xFFCB5C);
}

void files_draw_content(int x, int y, int w, int h) {
    vbe_fill_round_rect(x + 8, y + 10, 124, h - 20, 8, COLOR_BG_LIGHT);

    static const char *const places[5] = { "Home", "Desktop", "Documents", "Downloads", "Pictures" };
    vbe_fill_round_rect(x + 14, y + 18, 112, 26, 6, 0x3D4A9A);
    for (int i = 0; i < 5; i++) {
        vbe_fill_round_rect(x + 24, y + 26 + i * 30, 10, 10, 3, i == 0 ? 0xFFFFFF : 0x6C7396);
        theme_text(places[i], x + 42, y + 27 + i * 30, i == 0 ? 0xFFFFFF : 0xB8BCD6);
    }

    vbe_fill_round_rect(x + 144, y + 10, w - 144 - 14, 26, 6, 0x15172A);
    theme_text("/home/nebo", x + 156, y + 19, 0xB8BCD6);

    static const char *const dirs[6] = { "Desktop", "Documents", "Downloads", "Music", "Pictures", "Videos" };
    for (int i = 0; i < 6; i++) {
        int col = i % 3, row = i / 3;
        int ix = x + 156 + col * 130;
        int iy = y + 60 + row * 110;
        draw_folder(ix + 20, iy);
        theme_text_center(dirs[i], ix + 48, iy + 56, 0xD8DBEE);
    }
    theme_text("6 items", x + 156, y + h - 40, 0x8A8F9C);
}
