/* Editor state and main logic */
#ifndef VIA_EDITOR_H
#define VIA_EDITOR_H

#include "buffer.h"
#include "terminal.h"

typedef enum {
    MODE_NORMAL,
    MODE_INSERT,
    MODE_COMMAND
} EditorMode;

typedef struct {
    Buffer *buffer;
    EditorMode mode;
    size_t cursor_row;
    size_t cursor_col;
    size_t scroll_row;
    char filename[256];
    int running;
    TerminalSize term_size;
} Editor;

Editor* editor_new(void);
void editor_free(Editor *ed);
int editor_open_file(Editor *ed, const char *filename);
void editor_run(Editor *ed);
void editor_handle_key(Editor *ed, int key);
void editor_render(Editor *ed);
void editor_move_cursor(Editor *ed, int dr, int dc);
void editor_insert_char(Editor *ed, char ch);
void editor_delete_char(Editor *ed);

#endif
