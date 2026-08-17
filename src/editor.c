/* Main editor implementation */
#include "editor.h"
#include "command.h"
#include "utf8.h"
#include "terminal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Editor* editor_new(void)
{
    Editor *ed;
    ed = (Editor *)malloc(sizeof(Editor));
    if (!ed)
        return NULL;
    
    ed->buffer = buffer_new();
    if (!ed->buffer) {
        free(ed);
        return NULL;
    }
    
    ed->mode = MODE_NORMAL;
    ed->cursor_row = 0;
    ed->cursor_col = 0;
    ed->scroll_row = 0;
    ed->filename[0] = '\0';
    ed->running = 1;
    ed->pending_op = 0;
    ed->pending_count = 0;
    ed->yank_lines = NULL;
    ed->yank_count = 0;
    ed->visual_start_row = 0;
    ed->term_size.rows = 24;
    ed->term_size.cols = 80;
    ed->status[0] = '\0';
    ed->prev_cursor_row = 0;
    ed->prev_cursor_col = 0;
    ed->prev_scroll_row = 0;
    
    return ed;
}

void editor_free(Editor *ed)
{
    size_t i;
    if (!ed)
        return;
    if (ed->buffer)
        buffer_free(ed->buffer);
    if (ed->yank_lines) {
        for (i = 0; i < ed->yank_count; i++)
            free(ed->yank_lines[i]);
        free(ed->yank_lines);
    }
    free(ed);
}

int editor_open_file(Editor *ed, const char *filename)
{
    if (!ed || !filename)
        return -1;
    
    strncpy(ed->filename, filename, sizeof(ed->filename) - 1);
    ed->filename[sizeof(ed->filename) - 1] = '\0';
    
    if (buffer_load_file(ed->buffer, filename) != 0)
        return -1;
    
    ed->cursor_row = 0;
    ed->cursor_col = 0;
    ed->scroll_row = 0;
    
    return 0;
}

void editor_move_cursor(Editor *ed, int dr, int dc)
{
    size_t line_len;
    const char *line;

    if (!ed)
        return;

    if (dr != 0) {
        if (dr > 0 && ed->cursor_row < ed->buffer->num_lines - 1)
            ed->cursor_row += (size_t)dr;
        else if (dr < 0 && ed->cursor_row > 0)
            ed->cursor_row -= (size_t)(-dr);
    }

    if (dc != 0) {
        line = buffer_get_line(ed->buffer, ed->cursor_row);
        line_len = buffer_get_line_length(ed->buffer, ed->cursor_row);
        
        if (dc > 0) {
            /* Move right: skip to next UTF-8 character boundary */
            if (ed->cursor_col < line_len) {
                size_t char_len = utf8_char_len((const unsigned char *)(line + ed->cursor_col));
                ed->cursor_col += char_len;
                if (ed->cursor_col > line_len)
                    ed->cursor_col = line_len;
            }
        } else if (dc < 0) {
            /* Move left: skip to previous UTF-8 character start */
            if (ed->cursor_col > 0) {
                ed->cursor_col--;
                while (ed->cursor_col > 0 && !utf8_is_start((unsigned char)line[ed->cursor_col]))
                    ed->cursor_col--;
            }
        }
    }
    
    /* clamp cursor_col to line length */
    line_len = buffer_get_line_length(ed->buffer, ed->cursor_row);
    if (ed->cursor_col > line_len)
        ed->cursor_col = line_len;
}

void editor_insert_char(Editor *ed, char ch)
{
    if (!ed)
        return;
    
    buffer_insert_char(ed->buffer, ed->cursor_row, ed->cursor_col, ch);
    ed->cursor_col++;
}

void editor_insert_utf8(Editor *ed, int key)
{
    unsigned char utf8_buf[4];
    int len;
    int i;
    
    if (!ed)
        return;
    
    len = terminal_key_to_utf8(key, utf8_buf);
    for (i = 0; i < len; i++) {
        buffer_insert_char(ed->buffer, ed->cursor_row, ed->cursor_col, (char)utf8_buf[i]);
        ed->cursor_col++;
    }
}

void editor_delete_char(Editor *ed)
{
    const char *line;
    size_t char_len;
    size_t i;

    if (!ed || ed->cursor_col == 0)
        return;
    
    line = buffer_get_line(ed->buffer, ed->cursor_row);
    
    /* Move cursor back to find the start of the UTF-8 character */
    ed->cursor_col--;
    while (ed->cursor_col > 0 && !utf8_is_start((unsigned char)line[ed->cursor_col]))
        ed->cursor_col--;
    
    /* Determine character length at this position */
    char_len = utf8_char_len((const unsigned char *)(line + ed->cursor_col));
    
    /* Delete all bytes of this character */
    for (i = 0; i < char_len; i++) {
        buffer_delete_char(ed->buffer, ed->cursor_row, ed->cursor_col);
    }
}

void editor_delete_char_forward(Editor *ed)
{
    const char *line;
    size_t line_len;
    size_t char_len;
    size_t i;

    if (!ed)
        return;
    
    line = buffer_get_line(ed->buffer, ed->cursor_row);
    line_len = buffer_get_line_length(ed->buffer, ed->cursor_row);
    
    /* Check if cursor is at end of line */
    if (ed->cursor_col >= line_len)
        return;
    
    /* Determine character length at cursor position */
    char_len = utf8_char_len((const unsigned char *)(line + ed->cursor_col));
    
    /* Delete all bytes of this character */
    for (i = 0; i < char_len; i++) {
        buffer_delete_char(ed->buffer, ed->cursor_row, ed->cursor_col);
    }
}

void editor_render(Editor *ed)
{
    size_t row;
    size_t display_row;
    size_t visible_rows;
    const char *line;
    char status_bar[256];
    int status_len;
    int full_redraw;
    
    if (!ed)
        return;
    
    if (terminal_get_size(&ed->term_size) != 0) {
        ed->term_size.rows = 24;
        ed->term_size.cols = 80;
    }
    
    visible_rows = (size_t)ed->term_size.rows - 2;
    
    if (ed->cursor_row < ed->scroll_row)
        ed->scroll_row = ed->cursor_row;
    if (ed->cursor_row >= ed->scroll_row + visible_rows)
        ed->scroll_row = ed->cursor_row - visible_rows + 1;

    /* Only clear if scroll changed or status changed */
    full_redraw = (ed->scroll_row != ed->prev_scroll_row) || (ed->status[0] != '\0');
    if (full_redraw)
        terminal_clear();
    
    
    visible_rows = (size_t)ed->term_size.rows - 2;
    
    if (ed->cursor_row < ed->scroll_row)
        ed->scroll_row = ed->cursor_row;
    if (ed->cursor_row >= ed->scroll_row + visible_rows)
        ed->scroll_row = ed->cursor_row - visible_rows + 1;
    
    {
        size_t maxcol = (size_t)ed->term_size.cols;
        /* compute visual selection bounds if any */
        size_t v_srow = 0, v_erow = 0, v_scol = 0, v_ecol = 0;
        int have_visual = 0;
        if (ed->mode == MODE_VISUAL || ed->mode == MODE_VISUAL_LINE) {
            have_visual = 1;
            v_srow = ed->visual_start_row;
            v_scol = ed->visual_start_col;
            v_erow = ed->cursor_row;
            v_ecol = ed->cursor_col;
            if (v_srow > v_erow) { size_t t = v_srow; v_srow = v_erow; v_erow = t; }
            if (v_srow == v_erow && v_scol > v_ecol) { size_t t = v_scol; v_scol = v_ecol; v_ecol = t; }
        }

        for (display_row = 0; display_row < visible_rows; display_row++) {
            row = ed->scroll_row + display_row;

            terminal_move_cursor((int)display_row, 0);
            if (row < ed->buffer->num_lines) {
                line = buffer_get_line(ed->buffer, row);
                {
                    size_t len = strlen(line);
                    size_t display_col = 0;
                    size_t i;

                    for (i = 0; i < len && display_col < maxcol; ) {
                        int highlight = 0;
                        size_t char_len;
                        size_t char_end;
                        
                        char_len = utf8_char_len((const unsigned char *)(line + i));
                        char_end = i + char_len;
                        
                        if (have_visual) {
                            if (ed->mode == MODE_VISUAL_LINE) {
                                if (row >= v_srow && row <= v_erow)
                                    highlight = 1;
                            } else {
                                if (row > v_srow && row < v_erow)
                                    highlight = 1;
                                else if (row == v_srow && row == v_erow) {
                                    if (i >= v_scol && i < v_ecol)
                                        highlight = 1;
                                } else if (row == v_srow) {
                                    if (i >= v_scol)
                                        highlight = 1;
                                } else if (row == v_erow) {
                                    if (i < v_ecol)
                                        highlight = 1;
                                }
                            }
                        }

                        if (i == ed->cursor_col && row == ed->cursor_row && !have_visual) {
                            /* normal cursor highlight - highlight all bytes of this character */
                            terminal_write("\x1b[7m", 4);
                            terminal_write(line + i, char_len);
                            terminal_write("\x1b[0m", 4);
                        } else if (highlight) {
                            terminal_write("\x1b[7m", 4);
                            terminal_write(line + i, char_len);
                            terminal_write("\x1b[0m", 4);
                        } else {
                            terminal_write(line + i, char_len);
                        }
                        
                        i = char_end;
                        display_col++;
                    }

                }
            }
            terminal_clear_line();
        }
    }
    
    terminal_move_cursor((int)visible_rows, 0);
    terminal_clear_line();
    
    if (ed->status[0]) {
        status_len = sprintf(status_bar, "%s", ed->status);
    } else {
        status_len = sprintf(status_bar,
                             "[%s] (%zu,%zu) %s",
                             ed->mode == MODE_NORMAL ? "NORMAL" :
                             ed->mode == MODE_INSERT ? "INSERT" : "COMMAND",
                             ed->cursor_row + 1, ed->cursor_col + 1,
                             ed->buffer->modified ? "[+]" : "");
    }

    if (status_len > 0)
        terminal_write(status_bar, (size_t)status_len);

    /* clear status after rendering once */
    ed->status[0] = '\0';

    terminal_move_cursor((int)(ed->cursor_row - ed->scroll_row), (int)ed->cursor_col);

    /* Save state for next frame optimization */
    ed->prev_cursor_row = ed->cursor_row;
    ed->prev_cursor_col = ed->cursor_col;
    ed->prev_scroll_row = ed->scroll_row;
}

void editor_handle_key(Editor *ed, int key)
{
    static char cmd_buffer[256];
    static size_t cmd_len = 0;
    Command cmd;
    
    if (!ed)
        return;
    
    if (ed->mode == MODE_NORMAL) {
        /* numeric counts handling */
        if (key >= '1' && key <= '9') {
            ed->pending_count = ed->pending_count * 10 + (key - '0');
            return;
        }
        if (key == '0' && ed->pending_count > 0) {
            ed->pending_count = ed->pending_count * 10;
            return;
        }

        /* handle two-key operators like dd */
        if (ed->pending_op == 'd') {
            if (key == 'd') {
                int cnt = ed->pending_count ? ed->pending_count : 1;
                size_t i;
                size_t start = ed->cursor_row;
                for (i = 0; i < (size_t)cnt; i++) {
                    buffer_delete_line(ed->buffer, start);
                    if (start >= ed->buffer->num_lines && start > 0)
                        start--;
                }
                ed->cursor_row = start;
                ed->cursor_col = 0;
                ed->pending_op = 0;
                ed->pending_count = 0;
                return;
            } else {
                /* pending op didn't complete; clear and fall through to normal handling */
                ed->pending_op = 0;
            }
        }

        switch (key) {
            case 'd':
                /* start 'd' operator; wait for next key */
                ed->pending_op = 'd';
                return;
            case 'x': {
                /* delete character at cursor */
                int cnt = ed->pending_count ? ed->pending_count : 1;
                size_t i;
                for (i = 0; i < (size_t)cnt; i++) {
                    editor_delete_char_forward(ed);
                }
                ed->pending_count = 0;
                ed->pending_op = 0;
                return;
            }
            case 'p': {
                /* paste after: prefer charwise, else linewise */
                if (ed->yank_chars && ed->yank_chars_len > 0) {
                    /* paste after cursor: insert at cursor_col+1 */
                    size_t col = ed->cursor_col + 1;
                    editor_paste_chars(ed, ed->cursor_row, col);
                    /* move cursor to end of pasted chars approximately */
                    ed->cursor_col += ed->yank_chars_len;
                } else {
                    /* linewise paste after current line */
                    editor_paste_after(ed, ed->cursor_row);
                    /* move cursor to first pasted line */
                    if (ed->yank_count > 0)
                        ed->cursor_row = ed->cursor_row + 1;
                    ed->cursor_col = 0;
                }
                ed->pending_count = 0;
                ed->pending_op = 0;
                return;
            }

            case 'i':
                ed->mode = MODE_INSERT;
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case 'V':
                ed->mode = MODE_VISUAL_LINE;
                ed->visual_start_row = ed->cursor_row;
                ed->visual_start_col = ed->cursor_col;
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case 'v':
                ed->mode = MODE_VISUAL;
                ed->visual_start_row = ed->cursor_row;
                ed->visual_start_col = ed->cursor_col;
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case ':':
                ed->mode = MODE_COMMAND;
                cmd_len = 0;
                cmd_buffer[0] = '\0';
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case 'h':
            case 1003:
                editor_move_cursor(ed, 0, -1);
                ed->pending_op = 0;
                break;
            case 'l':
            case 1002:
                editor_move_cursor(ed, 0, 1);
                ed->pending_op = 0;
                break;
            case 'k':
            case 1000:
                editor_move_cursor(ed, -1, 0);
                ed->pending_op = 0;
                break;
            case 'j':
            case 1001:
                editor_move_cursor(ed, 1, 0);
                ed->pending_op = 0;
                break;
            case 'G':
                ed->cursor_row = ed->buffer->num_lines - 1;
                ed->cursor_col = 0;
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case 'g':
                ed->cursor_row = 0;
                ed->cursor_col = 0;
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            case 'J': {
                size_t next_row;
                const char *curr_line;
                const char *next_line;
                char joined[2048];
                
                /* join current line with next line */
                next_row = ed->cursor_row + 1;
                if (next_row < ed->buffer->num_lines) {
                    curr_line = buffer_get_line(ed->buffer, ed->cursor_row);
                    next_line = buffer_get_line(ed->buffer, next_row);
                    
                    /* Create joined line with space separator */
                    strcpy(joined, curr_line);
                    strcat(joined, " ");
                    strcat(joined, next_line);
                    
                    /* Delete both lines */
                    buffer_delete_line(ed->buffer, ed->cursor_row);
                    buffer_delete_line(ed->buffer, ed->cursor_row);
                    
                    /* Insert joined line at current position */
                    buffer_insert_line(ed->buffer, ed->cursor_row, joined);
                }
                ed->pending_op = 0;
                ed->pending_count = 0;
                break;
            }
        }
    } else if (ed->mode == MODE_INSERT) {
        if (key == 27) {
            ed->mode = MODE_NORMAL;
        } else if (key == '\n' || key == '\r') {
            size_t old_len;
            const char *old_line;
            char rest[1024];
            
            old_line = buffer_get_line(ed->buffer, ed->cursor_row);
            old_len = strlen(old_line);
            
            if (ed->cursor_col < old_len)
                strcpy(rest, old_line + ed->cursor_col);
            else
                rest[0] = '\0';
            
            buffer_insert_line(ed->buffer, ed->cursor_row + 1, rest);
            /* truncate current line at cursor */
            {
                char *cur = (char *)buffer_get_line(ed->buffer, ed->cursor_row);
                if (cur && ed->cursor_col <= strlen(cur))
                    cur[ed->cursor_col] = '\0';
            }
            
            ed->cursor_row++;
            ed->cursor_col = 0;
        } else if (key == '\b' || key == 127) {
            editor_delete_char(ed);
        } else if (key > 31 && key < 127) {
            editor_insert_char(ed, (char)key);
        } else if (key < 0) {
            /* Multi-byte UTF-8 character */
            editor_insert_utf8(ed, key);
        }
    } else if (ed->mode == MODE_COMMAND) {
        if (key == '\n' || key == '\r') {
            cmd_buffer[cmd_len] = '\0';
            cmd = command_parse(cmd_buffer);
            command_execute(ed, cmd);
            ed->mode = MODE_NORMAL;
            cmd_len = 0;
        } else if (key == 27) {
            ed->mode = MODE_NORMAL;
            cmd_len = 0;
        } else if (key == '\b' || key == 127) {
            if (cmd_len > 0)
                cmd_len--;
        } else if (key > 31 && key < 127 && cmd_len < sizeof(cmd_buffer) - 1) {
            cmd_buffer[cmd_len++] = (char)key;
        }
    } else if (ed->mode == MODE_VISUAL_LINE) {
        /* allow movement to expand visual selection */
        switch (key) {
            case 'k':
            case 1000:
                editor_move_cursor(ed, -1, 0);
                break;
            case 'j':
            case 1001:
                editor_move_cursor(ed, 1, 0);
                break;
            case 'd': {
                size_t a = ed->visual_start_row;
                size_t b = ed->cursor_row;
                size_t start = a < b ? a : b;
                size_t end = a < b ? b : a;
                size_t i;
                for (i = 0; i < end - start + 1; i++) {
                    buffer_delete_line(ed->buffer, start);
                }
                if (start >= ed->buffer->num_lines && start > 0)
                    start = ed->buffer->num_lines - 1;
                ed->cursor_row = start;
                ed->cursor_col = 0;
                ed->mode = MODE_NORMAL;
                break;
            }
            case 'y': {
                size_t a = ed->visual_start_row;
                size_t b = ed->cursor_row;
                size_t start = a < b ? a : b;
                size_t end = a < b ? b : a;
                editor_yank_lines(ed, start, end - start + 1);
                ed->mode = MODE_NORMAL;
                break;
            }
            case 27:
                ed->mode = MODE_NORMAL;
                break;
        }
    } else if (ed->mode == MODE_VISUAL) {
        /* character-wise visual mode */
        switch (key) {
            case 'k':
            case 1000:
                editor_move_cursor(ed, -1, 0);
                break;
            case 'j':
            case 1001:
                editor_move_cursor(ed, 1, 0);
                break;
            case 'h':
            case 1003:
                editor_move_cursor(ed, 0, -1);
                break;
            case 'l':
            case 1002:
                editor_move_cursor(ed, 0, 1);
                break;
            case 'd': {
                size_t srow = ed->visual_start_row;
                size_t scol = ed->visual_start_col;
                size_t erow = ed->cursor_row;
                size_t ecol = ed->cursor_col;
                if (srow > erow || (srow == erow && scol > ecol)) {
                    size_t t;
                    t = srow; srow = erow; erow = t;
                    t = scol; scol = ecol; ecol = t;
                }
                editor_yank_chars(ed, srow, scol, erow, ecol);
                editor_delete_range(ed, srow, scol, erow, ecol);
                ed->cursor_row = srow;
                ed->cursor_col = scol;
                ed->mode = MODE_NORMAL;
                break;
            }
            case 'y': {
                size_t srow = ed->visual_start_row;
                size_t scol = ed->visual_start_col;
                size_t erow = ed->cursor_row;
                size_t ecol = ed->cursor_col;
                if (srow > erow || (srow == erow && scol > ecol)) {
                    size_t t;
                    t = srow; srow = erow; erow = t;
                    t = scol; scol = ecol; ecol = t;
                }
                editor_yank_chars(ed, srow, scol, erow, ecol);
                ed->mode = MODE_NORMAL;
                break;
            }
            case 27:
                ed->mode = MODE_NORMAL;
                break;
        }
    }
}

void editor_run(Editor *ed)
{
    int key;
    
    if (!ed)
        return;
    
    if (terminal_init() != 0) {
        fprintf(stderr, "Failed to initialize terminal\n");
        return;
    }
    
    terminal_hide_cursor();
    
    while (ed->running) {
        editor_render(ed);
        
        if (terminal_read_key(&key) > 0) {
            editor_handle_key(ed, key);
        }
    }
    
    terminal_show_cursor();
    terminal_cleanup();
}
