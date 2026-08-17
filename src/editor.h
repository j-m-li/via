/* Editor state and main logic */
#ifndef VIA_EDITOR_H
#define VIA_EDITOR_H

#include "buffer.h"
#include "terminal.h"

typedef enum {
    MODE_NORMAL,
    MODE_INSERT,
    MODE_COMMAND,
    MODE_VISUAL_LINE,
    MODE_VISUAL
} EditorMode;

typedef struct {
    Buffer *buffer;
    EditorMode mode;
    size_t cursor_row;
    size_t cursor_col;
    size_t scroll_row;
    char filename[256];
    int running;
    char pending_op; /* e.g. 'd' for dd */
    int pending_count; /* numeric prefix */
    /* yank buffer for linewise yanks */
    char **yank_lines;
    size_t yank_count;
    /* yank buffer for character-wise yanks */
    char *yank_chars;
    size_t yank_chars_len;
    /* visual mode start */
    size_t visual_start_row;
    size_t visual_start_col;
    TerminalSize term_size;
    char status[128];
    /* render optimization */
    size_t prev_cursor_row;
    size_t prev_cursor_col;
    size_t prev_scroll_row;
} Editor;

Editor* editor_new(void);
void editor_free(Editor *ed);
int editor_open_file(Editor *ed, const char *filename);
void editor_run(Editor *ed);
void editor_handle_key(Editor *ed, int key);
void editor_render(Editor *ed);
void editor_move_cursor(Editor *ed, int dr, int dc);
void editor_insert_char(Editor *ed, char ch);
void editor_insert_utf8(Editor *ed, int key);
void editor_delete_char(Editor *ed);
void editor_delete_char_forward(Editor *ed);

/* yank/paste helpers */
int editor_yank_lines(Editor *ed, size_t start, size_t count);
int editor_paste_after(Editor *ed, size_t after);
int editor_yank_chars(Editor *ed, size_t srow, size_t scol, size_t erow, size_t ecol);
int editor_delete_range(Editor *ed, size_t srow, size_t scol, size_t erow, size_t ecol);
int editor_paste_chars(Editor *ed, size_t row, size_t col);

#endif
