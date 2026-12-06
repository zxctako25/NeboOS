#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

enum {
    C_FG,
    C_GREEN,
    C_BLUE,
    C_YELLOW,
    C_RED,
    C_GRAY,
    C_CYAN,
    C_MAG,
    C_DARK
};

void shell_init(void);
void shell_draw(int x, int y, int w, int h, int focused, int blink);
void shell_input_rect(int x, int y, int w, int h, int *rx, int *ry, int *rw, int *rh);
void shell_handle_key(char c);
int  shell_should_close(void);

void say(const char *s, uint8_t col);
void shell_clear(void);
void shell_request_close(void);

const char *shell_get_cwd(void);
void shell_set_cwd(const char *path);
int shell_history_count(void);
const char *shell_history_get(int i);

#endif
