#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>

void mouse_init(void);
void mouse_poll(void);
int mouse_get_x(void);
int mouse_get_y(void);
int mouse_get_left_click(void);
int mouse_get_right_click(void);

#endif
