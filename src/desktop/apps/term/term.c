#include "term.h"
#include "../../theme/theme.h"
#include "../../../drivers/vbe.h"
#include "../../../drivers/font8x8.h"

void term_draw(int x, int y, int w, int h, int focused, int blink) {
    shell_draw(x, y, w, h, focused, blink);
}
