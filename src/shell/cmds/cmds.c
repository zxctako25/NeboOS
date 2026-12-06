#include "cmds.h"
#include "../sys/sys.h"
#include "../../drivers/vbe.h"

#define VERSION "0.1"

const char *const cmd_names[] = {
    "cat", "cd", "clear", "echo", "exit", "help", "history", "hostname",
    "ls", "neofetch", "poweroff", "pwd", "reboot", "uname", "whoami"
};

const int cmd_count = (int)(sizeof(cmd_names) / sizeof(cmd_names[0]));

static const char *const home_dirs[] = {
    "Desktop", "Documents", "Downloads", "Music", "Pictures", "Videos"
};

static int seq(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static int slen(const char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static void utoa(uint32_t v, char *b) {
    char t[12]; int i = 0, j = 0;
    if (v == 0)
        t[i++] = '0';

    while (v) {
        t[i++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (i)
        b[j++] = t[--i];
    b[j] = 0;
}

static int at_home(void) {
    return seq(shell_get_cwd(), "~");
}

static void help_row(const char *name, const char *desc) {
    char pad[12];
    int n = slen(name), i = 0;
    while (n + i < 10 && i < 10) {
        pad[i] = ' ';
        i++;
    }

    pad[i] = 0;
    say("  ", C_FG);
    say(name, C_CYAN);
    say(pad, C_FG);
    say(desc, C_GRAY);
    say("\n", C_FG);
}

static void cmd_help(void) {
    say("NeboOS shell - available commands:\n", C_YELLOW);
    help_row("help", "show this help");
    help_row("clear", "clear the screen  (Ctrl+L)");
    help_row("echo", "print text");
    help_row("ls", "list directory contents");
    help_row("cat", "print a file (readme.txt, motd)");
    help_row("cd", "change directory");
    help_row("pwd", "print working directory");
    help_row("whoami", "print current user");
    help_row("hostname", "print host name");
    help_row("uname", "system information (-a)");
    help_row("neofetch", "system summary");
    help_row("history", "show command history");
    help_row("reboot", "restart the computer");
    help_row("poweroff", "shut down the computer");
    help_row("exit", "close the terminal");
    say("\nTab completes commands, Up/Down browse history.\n", C_GRAY);
}

static void cmd_neofetch(void) {
    char num[12], res[32];
    int w = vbe_get_width(), h = vbe_get_height();
    int n = 0, k = 0;

    utoa((uint32_t)w, num);
    while (num[k])
        res[n++] = num[k++];

    res[n++] = 'x';
    utoa((uint32_t)h, num);
    k = 0;
    while (num[k])
        res[n++] = num[k++];
    res[n] = 0;

    static const char *const logo[] = {
        "      .--.      ", "   .-(    ).    ", "  (___.__)__)   ",
        "                ", "   N e b o O S  ", "                ", "                ",
    };

    for (int i = 0; i < 7; i++) {
        say(logo[i], C_BLUE);
        switch (i) {
            case 0:
                say("nebo", C_GREEN);
                say("@", C_FG);
                say("neboos\n", C_GREEN);
                break;
            case 1:
                say("-----------\n", C_GRAY);
                break;
            case 2:
                say("OS: ", C_CYAN);
                say("NeboOS " VERSION " i386\n", C_FG);
                break;
            case 3:
                say("Kernel: ", C_CYAN);
                say("nebo-kernel\n", C_FG);
                break;
            case 4:
                say("Shell: ", C_CYAN);
                say("nebosh\n", C_FG);
                break;
            case 5:
                say("Resolution: ", C_CYAN);
                say(res, C_FG);
                say("\n", C_FG);
                break;
            case 6:
                say("##", C_RED);
                say("##", C_YELLOW);
                say("##", C_GREEN);
                say("##", C_CYAN);
                say("##", C_BLUE);
                say("##\n", C_MAG);
                break;
        }
    }
}

static void cmd_ls(void) {
    if (!at_home())
        return;

    for (int i = 0; i < 6; i++) {
        say(home_dirs[i], C_BLUE);
        say("  ", C_FG);
    }
    say("readme.txt\n", C_FG);
}

static void cmd_cat(int argc, char **argv) {
    if (argc < 2) {
        say("cat: missing file operand\n", C_RED);
        return;
    }

    if (at_home() && seq(argv[1], "readme.txt")) {
        say("Welcome to NeboOS!\n", C_YELLOW);
        say("A tiny hobby operating system written from scratch.\n", C_FG);
        say("\nTry: ls, neofetch, help\n", C_GRAY);
    } else if (at_home() && seq(argv[1], "motd")) {
        say("The sky is the limit.\n", C_CYAN);
    } else {
        say("cat: ", C_RED); say(argv[1], C_RED); say(": No such file or directory\n", C_RED);
    }
}

static void cmd_cd(int argc, char **argv) {
    if (argc < 2 || seq(argv[1], "~") || seq(argv[1], "..") || seq(argv[1], "/")) {
        shell_set_cwd("~");
        return;
    }

    if (seq(argv[1], "."))
        return;
    if (at_home()) {
        for (int i = 0; i < 6; i++) {
            if (seq(argv[1], home_dirs[i])) {
                char path[24] = "~/";
                int n = 2, k = 0;
                while (home_dirs[i][k] && n < 23)
                    path[n++] = home_dirs[i][k++];
                path[n] = 0;
                shell_set_cwd(path);
                return;
            }
        }
    }
    say("bash: cd: ", C_RED); say(argv[1], C_RED); say(": No such file or directory\n", C_RED);
}

static void cmd_pwd(void) {
    if (at_home()) {
        say("/home/nebo\n", C_FG);
        return;
    }
    say("/home/nebo/", C_FG);
    say(shell_get_cwd() + 2, C_FG);
    say("\n", C_FG);
}

static void cmd_history(void) {
    int n = shell_history_count();
    for (int i = 0; i < n; i++) {
        char num[12], pad[8];
        utoa((uint32_t)(i + 1), num);
        int k = 0, len = slen(num);
        while (len + k < 4)
            pad[k++] = ' ';

        pad[k] = 0;
        say(pad, C_GRAY);
        say(num, C_GRAY);
        say("  ", C_FG);
        say(shell_history_get(i), C_FG);
        say("\n", C_FG);
    }
}

void cmd_run(const char *line) {
    char buf[128];
    int i = 0;
    while (line[i] && i < 127) {
        buf[i] = line[i];
        i++;
    }
    buf[i] = 0;

    char *argv[8];
    int argc = 0;
    char *p = buf;
    while (*p) {
        while (*p == ' ')
            *p++ = 0;

        if (!*p)
            break;
        if (argc < 8)
            argv[argc++] = p;
        while (*p && *p != ' ')
            p++;
    }
    if (argc == 0)
        return;

    const char *c = argv[0];

    if (seq(c, "help"))
        cmd_help();
    else if (seq(c, "clear"))
        shell_clear();
    else if (seq(c, "echo")) {
        for (int j = 1; j < argc; j++) {
            if (j > 1)
                say(" ", C_FG);
            say(argv[j], C_FG);
        }
        say("\n", C_FG);
    }
    else if (seq(c, "ls"))
        cmd_ls();
    else if (seq(c, "cat"))
        cmd_cat(argc, argv);
    else if (seq(c, "cd"))
        cmd_cd(argc, argv);
    else if (seq(c, "pwd"))
        cmd_pwd();
    else if (seq(c, "whoami"))
        say("nebo\n", C_FG);
    else if (seq(c, "hostname"))
        say("neboos\n", C_FG);
    else if (seq(c, "uname")) {
        if (argc > 1 && seq(argv[1], "-a"))
            say("NeboOS neboos " VERSION " #1 i386 NeboOS\n", C_FG);
        else
            say("NeboOS\n", C_FG);
    }
    else if (seq(c, "neofetch"))
        cmd_neofetch();
    else if (seq(c, "history"))
        cmd_history();
    else if (seq(c, "reboot")) {
        say("Restarting...\n", C_YELLOW);
        sys_reboot();
    }
    else if (seq(c, "poweroff") || seq(c, "shutdown")) {
        say("Powering off...\n", C_YELLOW);
        sys_poweroff();
    }
    else if (seq(c, "exit"))
        shell_request_close();
    else {
        say("bash: ", C_RED);
        say(c, C_RED);
        say(": command not found\n", C_RED);
    }
}
