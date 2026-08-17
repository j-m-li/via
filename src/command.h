/* Command parsing and execution */
#ifndef VIA_COMMAND_H
#define VIA_COMMAND_H

#include "editor.h"

typedef enum {
    CMD_NONE,
    CMD_QUIT,
    CMD_QUIT_FORCE,
    CMD_WRITE,
    CMD_WRITE_QUIT,
    CMD_UNKNOWN
} CommandType;

typedef struct {
    CommandType type;
    char args[256];
} Command;

Command command_parse(const char *input);
int command_execute(Editor *ed, Command cmd);

#endif
