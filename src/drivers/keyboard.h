#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

#define KEY_UP ((char)0x80)
#define KEY_DOWN ((char)0x81)
#define KEY_LEFT ((char)0x82)
#define KEY_RIGHT ((char)0x83)
#define KEY_HOME ((char)0x84)
#define KEY_END ((char)0x85)
#define KEY_DEL ((char)0x86)

void keyboard_init(void);
int keyboard_has_key(void);
char keyboard_getchar(void);

#endif
