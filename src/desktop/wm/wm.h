#ifndef WM_H
#define WM_H

#include <stdint.h>

#define TITLE_H 32
#define TASK_H  44

enum {
    WM_FILES = 0,
    WM_TERM = 1,
    WM_COUNT = 2
};

void wm_init(int sw, int sh);
void wm_open(int id);
void wm_close(int id);
void wm_raise(int id);

int wm_top_open(void);
int wm_at(int px, int py);
int wm_zorder(int k);
int wm_is_open(int id);
const char *wm_get_title(int id);
void wm_get_bounds(int id, int *x, int *y, int *w, int *h);
void wm_set_pos(int id, int x, int y);

void wm_drag_start(int id, int mx, int my);
void wm_drag_update(int mx, int my);
void wm_drag_stop(void);
int wm_drag_active(void);

void wm_dirty_add(int x, int y, int w, int h);
void wm_dirty_window(int id);
void wm_dirty_taskbar(void);
int wm_dirty_take(int *x, int *y, int *w, int *h);

#endif
