#include "shell.h"
#include "../drivers/vbe.h"
#include "../drivers/font8x8.h"
#include "../drivers/keyboard.h"
#include "cmds/cmds.h"

#define COLS 66
#define MAX_LINES 200
#define INPUT_MAX 120
#define HIST_MAX 16
#define LH 16
#define CW 8

#define VERSION "0.1"

static const uint32_t palette[] = {
    0xE6E6E6, 0x8AE234, 0x729FCF, 0xFCE94F, 0xEF5350,
    0x8A8F9C, 0x34E2E2, 0xAD7FA8, 0x14161F,
};

static char lines[MAX_LINES][COLS + 1];
static uint8_t lcol[MAX_LINES][COLS];
static uint8_t llen[MAX_LINES];
static int nl = 0;

static char pend[COLS + 1];
static uint8_t pcol[COLS];
static int plen = 0;

static char input[INPUT_MAX + 1];
static int in_len = 0, in_pos = 0;

static char hist[HIST_MAX][INPUT_MAX + 1];
static int hist_n = 0, hist_pos = 0;
static char saved_input[INPUT_MAX + 1];

static char cwd[24] = "~";
static int want_close = 0;

static int slen(const char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;

}

static int seq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static int sstarts(const char *s, const char *prefix) {
    while (*prefix) {
        if (*s++ != *prefix++)
            return 0;
    }
    return 1;
}

static void scopy(char *d, const char *s, int max) {
    int i = 0;
    while (s[i] && i < max - 1) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}

static void line_add(const char *s, uint8_t col) {
    while (*s && plen < COLS) {
        pend[plen] = *s++;
        pcol[plen] = col;
        plen++;
    }
}

static void line_end(void) {
    int idx = nl % MAX_LINES;
    for (int i = 0; i < plen; i++) {
        lines[idx][i] = pend[i];
        lcol[idx][i] = pcol[i];
    }
    lines[idx][plen] = 0;
    llen[idx] = (uint8_t)plen;
    nl++;
    plen = 0;
}

void say(const char *s, uint8_t col) {
    for (; *s; s++) {
        if (*s == '\n') {
            line_end();
        } else if (plen < COLS) {
            pend[plen] = *s;
            pcol[plen] = col;
            plen++;
        }
    }
}

static void echo_command_line(void) {
    line_add("nebo@neboos:", C_GREEN);
    line_add(cwd, C_BLUE);
    line_add("$ ", C_FG);
    line_add(input, C_FG);
    line_end();
}

void shell_init(void) {
    nl = 0; plen = 0;
    in_len = in_pos = 0; input[0] = 0;
    hist_n = hist_pos = 0;
    scopy(cwd, "~", sizeof(cwd));
    want_close = 0;
    say("NeboOS " VERSION " (i386) terminal\n", C_CYAN);
    say("Type 'help' for a list of commands.\n", C_GRAY);
    say("\n", C_FG);
}

int shell_should_close(void) {
    int r = want_close;
    want_close = 0;
    return r;
}

void shell_clear(void) {
    nl = 0;
    plen = 0;
}

void shell_request_close(void) {
    want_close = 1;
}

const char *shell_get_cwd(void) {
    return cwd;
}

void shell_set_cwd(const char *path) {
    scopy(cwd, path, sizeof(cwd));
}

int shell_history_count(void) {
    return hist_n;
}

const char *shell_history_get(int i) {
    return (i >= 0 && i < hist_n) ? hist[i] : "";
}

static void set_input(const char *s) {
    scopy(input, s, INPUT_MAX + 1);
    in_len = slen(input);
    in_pos = in_len;
}

static void history_add(const char *s) {
    if (hist_n > 0 && seq(hist[hist_n - 1], s)) {
        hist_pos = hist_n;
        return;
    }

    if (hist_n == HIST_MAX) {
        for (int i = 1; i < HIST_MAX; i++)
            scopy(hist[i - 1], hist[i], INPUT_MAX + 1);
        hist_n--;
    }
    scopy(hist[hist_n++], s, INPUT_MAX + 1);
    hist_pos = hist_n;
}

static void add_wrapped(const char *s, uint8_t col) {
    int n = slen(s);
    if (plen + n + 2 > COLS && plen > 0)
        line_end();
    line_add(s, col);
    line_add("  ", C_FG);
}

static void complete(void) {
    if (in_pos != in_len)
        return;
    for (int i = 0; i < in_len; i++) if (input[i] == ' ')
        return;

    int matches = 0, last = -1;
    for (int i = 0; i < cmd_count; i++) {
        if (sstarts(cmd_names[i], input)) {
            matches++;
            last = i;
        }
    }
    if (matches == 1) {
        set_input(cmd_names[last]);
        if (in_len < INPUT_MAX) {
            input[in_len++] = ' ';
            input[in_len] = 0;
            in_pos = in_len;
        }
    } else if (matches > 1) {
        echo_command_line();
        for (int i = 0; i < cmd_count; i++) {
            if (sstarts(cmd_names[i], input))
                add_wrapped(cmd_names[i], C_CYAN);
        }
        if (plen > 0)
            line_end();
    }
}

void shell_handle_key(char c) {
    if (c == '\n') {
        echo_command_line();
        char work[INPUT_MAX + 1];
        scopy(work, input, INPUT_MAX + 1);
        if (in_len > 0)
            history_add(input);

        in_len = in_pos = 0;
        input[0] = 0;
        hist_pos = hist_n;
        cmd_run(work);
        if (plen > 0) line_end();
    } else if (c == '\b') {
        if (in_pos > 0) {
            for (int i = in_pos - 1; i < in_len; i++)
                input[i] = input[i + 1];
            in_pos--; in_len--;
        }
    } else if (c == KEY_DEL) {
        if (in_pos < in_len) {
            for (int i = in_pos; i < in_len; i++)
                input[i] = input[i + 1];
            in_len--;
        }
    } else if (c == KEY_LEFT) {
        if (in_pos > 0)
            in_pos--;
    } else if (c == KEY_RIGHT) {
        if (in_pos < in_len)
            in_pos++;
    } else if (c == KEY_HOME || c == 0x01) {
        in_pos = 0;
    } else if (c == KEY_END || c == 0x05) {
        in_pos = in_len;
    } else if (c == KEY_UP) {
        if (hist_pos > 0) {
            if (hist_pos == hist_n)
                scopy(saved_input, input, INPUT_MAX + 1);
            hist_pos--;
            set_input(hist[hist_pos]);
        }
    } else if (c == KEY_DOWN) {
        if (hist_pos < hist_n) {
            hist_pos++;
            set_input(hist_pos == hist_n ? saved_input : hist[hist_pos]);
        }
    } else if (c == '\t') {
        complete();
    } else if (c == 0x03) {
        echo_command_line();
        line_add("^C", C_GRAY);
        line_end();
        in_len = in_pos = 0;
        input[0] = 0;
        hist_pos = hist_n;
    } else if (c == 0x0C) {
        nl = 0;
    } else if (c == 0x15) {
        in_len = in_pos = 0;
        input[0] = 0;
    } else if (c >= 32 && c < 127) {
        if (in_len < INPUT_MAX) {
            for (int i = in_len; i >= in_pos; i--)
                input[i + 1] = input[i];
            input[in_pos++] = c;
            in_len++;
        }
    }
}

static void txt(const char *s, int x, int y, uint32_t col) {
    if (!vbe_rect_visible(x, y, slen(s) * CW, 8))
        return;
    gfx_draw_string(s, x, y, col);
}

static void draw_runs(int px, int py, const char *t, const uint8_t *c, int n) {
    int i = 0;
    char buf[COLS + 2];
    while (i < n) {
        int j = i;
        while (j < n && c[j] == c[i]) {
            buf[j - i] = t[j];
            j++;
        }
        buf[j - i] = 0;
        txt(buf, px + i * CW, py, palette[c[i]]);
        i = j;
    }
}

static int visible_rows(int h) {
    int r = (h - 16) / LH;
    return r < 1 ? 1 : r;
}

static int input_row(int h) {
    int rows = visible_rows(h);
    int total = nl + 1;
    int first = total > rows ? total - rows : 0;
    return nl - first;
}

void shell_input_rect(int x, int y, int w, int h, int *rx, int *ry, int *rw, int *rh) {
    *rx = x;
    *ry = y + 8 + input_row(h) * LH;
    *rw = w;
    *rh = LH;
}

void shell_draw(int x, int y, int w, int h, int focused, int blink) {
    (void)w;
    (void)focused;
    (void)blink;
    int rows = visible_rows(h);
    int total = nl + 1;
    int first = total > rows ? total - rows : 0;
    int px = x + 12;

    for (int r = 0; r < rows; r++) {
        int idx = first + r;
        int py = y + 8 + r * LH;
        if (idx > nl)
            break;

        if (idx < nl) {
            int k = idx % MAX_LINES;
            draw_runs(px, py + 4, lines[k], lcol[k], llen[k]);
            continue;
        }

        char t[COLS + 1];
        uint8_t cl[COLS];
        int n = 0;
        const char *p;
        p = "nebo@neboos:";
        while (*p && n < COLS) {
            t[n] = *p++;
            cl[n++] = C_GREEN;
        }

        p = cwd;
        while (*p && n < COLS) {
            t[n] = *p++;
            cl[n++] = C_BLUE;
        }

        p = "$ ";
        while (*p && n < COLS) {
            t[n] = *p++;
            cl[n++] = C_FG;
        }

        for (int i = 0; i < in_len && n < COLS; i++) {
            t[n] = input[i];
            cl[n++] = C_FG;
        }
        draw_runs(px, py + 4, t, cl, n);
    }
}
