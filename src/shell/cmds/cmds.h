#ifndef CMDS_H
#define CMDS_H

#include <stdint.h>
#include "../shell.h"

void cmd_run(const char *line);

extern const char *const cmd_names[];
extern const int cmd_count;

#endif
