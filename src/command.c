/* Command parsing and execution */
#include "command.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

Command command_parse(const char *input)
{
    Command cmd;
    const char *ptr;
    
    cmd.type = CMD_NONE;
    cmd.args[0] = '\0';
    
    if (!input)
        return cmd;
    
    while (*input && (*input == ' ' || *input == ':'))
        input++;
    
    if (strncmp(input, "q!", 2) == 0) {
        cmd.type = CMD_QUIT_FORCE;
        input += 2;
    } else if (strncmp(input, "q", 1) == 0 && (input[1] == '\0' || input[1] == ' ')) {
        cmd.type = CMD_QUIT;
        input += 1;
    } else if (strncmp(input, "wq", 2) == 0) {
        cmd.type = CMD_WRITE_QUIT;
        input += 2;
    } else if (strncmp(input, "w", 1) == 0) {
        cmd.type = CMD_WRITE;
        input += 1;
    } else {
        cmd.type = CMD_UNKNOWN;
    }
    
    while (*input && (*input == ' ' || *input == '\t'))
        input++;
    
    ptr = input;
    while (*ptr && *ptr != '\n' && *ptr != '\r')
        ptr++;
    
    if (ptr - input > 0 && ptr - input < (int)sizeof(cmd.args)) {
        strncpy(cmd.args, input, ptr - input);
        cmd.args[ptr - input] = '\0';
    }
    
    return cmd;
}

int command_execute(Editor *ed, Command cmd)
{
    if (!ed)
        return -1;
    
    switch (cmd.type) {
        case CMD_QUIT:
            if (ed->buffer && ed->buffer->modified) {
                /* refuse to quit if modified */
                sprintf(ed->status, "No write since last change (use :q! to force)");
                return -1;
            }
            ed->running = 0;
            return 0;

        case CMD_QUIT_FORCE:
            /* force quit regardless of modified state */
            ed->running = 0;
            return 0;
        
        case CMD_WRITE:
            if (ed->buffer && ed->filename[0]) {
                return buffer_save_file(ed->buffer, ed->filename);
            }
            return -1;
        
        case CMD_WRITE_QUIT:
            if (ed->buffer && ed->filename[0]) {
                if (buffer_save_file(ed->buffer, ed->filename) == 0) {
                    ed->running = 0;
                    return 0;
                }
            }
            return -1;
        
        case CMD_UNKNOWN:
        case CMD_NONE:
        default:
            return -1;
    }
}
