#ifndef TASKBAR_H
#define TASKBAR_H

#define TB_START_X 8
#define TB_START_W 84
#define TB_BTN_X0 104
#define TB_BTN_STEP 128
#define TB_BTN_W 120

void taskbar_draw(int sw, int sh, int menu_open, int start_hover, int clock_h, int clock_m);

#endif
