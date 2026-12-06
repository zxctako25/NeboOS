#include "wm.h"

typedef struct {
    int x, y, w, h;
    int open;
    const char *title;
} win_t;

static win_t wins[WM_COUNT];
static int zorder[2] = { WM_TERM, WM_FILES };
static int drag_win = -1, drag_ox = 0, drag_oy = 0;
static int sw = 0, sh = 0;
static int dirty = 0, dx0 = 0, dy0 = 0, dx1 = 0, dy1 = 0;

void wm_init(int w, int h) {
    sw = w;
    sh = h;

    wins[WM_FILES].w = 560; wins[WM_FILES].h = 380;
    wins[WM_FILES].x = (sw - 560) / 2 - 60;
    wins[WM_FILES].y = (sh - TASK_H - 380) / 2 - 40;
    wins[WM_FILES].open = 1;
    wins[WM_FILES].title = "Files";

    wins[WM_TERM].w = 560; wins[WM_TERM].h = 400;
    wins[WM_TERM].x = (sw - 560) / 2 + 40;
    wins[WM_TERM].y = (sh - TASK_H - 400) / 2 + 30;
    wins[WM_TERM].open = 0;
    wins[WM_TERM].title = "Terminal";

    zorder[0] = WM_TERM;
    zorder[1] = WM_FILES;
    drag_win = -1;
    dirty = 0;
}

void wm_dirty_add(int x, int y, int w, int h) {
    int x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > sw) x1 = sw;
    if (y1 > sh) y1 = sh;
    if (x1 <= x || y1 <= y) return;
    if (!dirty) {
        dx0 = x; dy0 = y; dx1 = x1; dy1 = y1; dirty = 1;
    } else {
        if (x < dx0) dx0 = x;
        if (y < dy0) dy0 = y;
        if (x1 > dx1) dx1 = x1;
        if (y1 > dy1) dy1 = y1;
    }
}

void wm_dirty_window(int id) {
    win_t *w = &wins[id];
    wm_dirty_add(w->x - 14, w->y - 10, w->w + 28, w->h + 32);
}

void wm_dirty_taskbar(void) {
    wm_dirty_add(0, sh - TASK_H, sw, TASK_H);
}

int wm_dirty_take(int *x, int *y, int *w, int *h) {
    if (!dirty) return 0;
    *x = dx0; *y = dy0; *w = dx1 - dx0; *h = dy1 - dy0;
    dirty = 0;
    return 1;
}

void wm_raise(int id) {
    if (zorder[1] == id) return;
    zorder[0] = zorder[1];
    zorder[1] = id;
    wm_dirty_window(WM_FILES);
    wm_dirty_window(WM_TERM);
    wm_dirty_taskbar();
}

void wm_open(int id) {
    wins[id].open = 1;
    wm_raise(id);
    wm_dirty_window(id);
    wm_dirty_taskbar();
}

void wm_close(int id) {
    wins[id].open = 0;
    if (drag_win == id) drag_win = -1;
    wm_dirty_window(id);
    wm_dirty_taskbar();
}

int wm_top_open(void) {
    for (int k = 1; k >= 0; k--) if (wins[zorder[k]].open) return zorder[k];
    return -1;
}

int wm_at(int px, int py) {
    for (int k = 1; k >= 0; k--) {
        win_t *w = &wins[zorder[k]];
        if (w->open && px >= w->x && px < w->x + w->w && py >= w->y && py < w->y + w->h)
            return zorder[k];
    }
    return -1;
}

int wm_zorder(int k) { return zorder[k]; }
int wm_is_open(int id) { return wins[id].open; }
const char *wm_get_title(int id) { return wins[id].title; }

void wm_get_bounds(int id, int *x, int *y, int *w, int *h) {
    *x = wins[id].x; *y = wins[id].y; *w = wins[id].w; *h = wins[id].h;
}

void wm_set_pos(int id, int x, int y) {
    wm_dirty_window(id);
    wins[id].x = x;
    wins[id].y = y;
    wm_dirty_window(id);
}

void wm_drag_start(int id, int mx, int my) {
    drag_win = id;
    drag_ox = mx - wins[id].x;
    drag_oy = my - wins[id].y;
}

void wm_drag_update(int mx, int my) {
    if (drag_win < 0) return;
    win_t *w = &wins[drag_win];
    int nx = mx - drag_ox, ny = my - drag_oy;
    if (nx + w->w > sw) nx = sw - w->w;
    if (ny + w->h > sh - TASK_H) ny = sh - TASK_H - w->h;
    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    if (nx == w->x && ny == w->y) return;
    wm_set_pos(drag_win, nx, ny);
}

void wm_drag_stop(void) {
    drag_win = -1;
}

int  wm_drag_active(void) {
    return drag_win >= 0;
}
