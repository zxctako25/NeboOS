#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

void keyboard_init(void);
int keyboard_has_key(void);
char keyboard_getchar(void);

#endif
