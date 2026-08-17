/* Main editor implementation */
#include "editor.h"
#include "command.h"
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
    ed->term_size.rows = 24;
    ed->term_size.cols = 80;
    
    return ed;
}

void editor_free(Editor *ed)
{
    if (!ed)
        return;
    if (ed->buffer)
        buffer_free(ed->buffer);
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
    
    if (!ed)
        return;
    
    if (dr != 0) {
        if (dr > 0 && ed->cursor_row < ed->buffer->num_lines - 1)
            ed->cursor_row += (size_t)dr;
        else if (dr < 0 && ed->cursor_row > 0)
            ed->cursor_row -= (size_t)(-dr);
    }
    
    if (dc != 0) {
        line_len = buffer_get_line_length(ed->buffer, ed->cursor_row);
        if (dc > 0 && ed->cursor_col < line_len)
            ed->cursor_col += (size_t)dc;
        else if (dc < 0 && ed->cursor_col > 0)
            ed->cursor_col -= (size_t)(-dc);
    }
}

void editor_insert_char(Editor *ed, char ch)
{
    if (!ed)
        return;
    
    buffer_insert_char(ed->buffer, ed->cursor_row, ed->cursor_col, ch);
    ed->cursor_col++;
}

void editor_delete_char(Editor *ed)
{
    if (!ed || ed->cursor_col == 0)
        return;
    
    ed->cursor_col--;
    buffer_delete_char(ed->buffer, ed->cursor_row, ed->cursor_col);
}

void editor_render(Editor *ed)
{
    size_t row;
    size_t display_row;
    size_t visible_rows;
    const char *line;
    char status_bar[256];
    int status_len;
    
    if (!ed)
        return;
    
    terminal_clear();
    
    if (terminal_get_size(&ed->term_size) != 0) {
        ed->term_size.rows = 24;
        ed->term_size.cols = 80;
    }
    
    visible_rows = (size_t)ed->term_size.rows - 2;
    
    if (ed->cursor_row < ed->scroll_row)
        ed->scroll_row = ed->cursor_row;
    if (ed->cursor_row >= ed->scroll_row + visible_rows)
        ed->scroll_row = ed->cursor_row - visible_rows + 1;
    
    for (display_row = 0; display_row < visible_rows; display_row++) {
        row = ed->scroll_row + display_row;
        
        terminal_move_cursor((int)display_row, 0);
        if (row < ed->buffer->num_lines) {
            line = buffer_get_line(ed->buffer, row);
            terminal_write(line, strlen(line));
        }
        terminal_clear_line();
    }
    
    terminal_move_cursor((int)visible_rows, 0);
    terminal_clear_line();
    
    status_len = sprintf(status_bar,
                         "[%s] (%zu,%zu) %s",
                         ed->mode == MODE_NORMAL ? "NORMAL" :
                         ed->mode == MODE_INSERT ? "INSERT" : "COMMAND",
                         ed->cursor_row + 1, ed->cursor_col + 1,
                         ed->buffer->modified ? "[+]" : "");
    
    if (status_len > 0)
        terminal_write(status_bar, (size_t)status_len);
    
    terminal_move_cursor((int)(ed->cursor_row - ed->scroll_row), (int)ed->cursor_col);
}

void editor_handle_key(Editor *ed, int key)
{
    char cmd_buffer[256];
    static size_t cmd_len = 0;
    Command cmd;
    
    if (!ed)
        return;
    
    if (ed->mode == MODE_NORMAL) {
        switch (key) {
            case 'i':
                ed->mode = MODE_INSERT;
                break;
            case ':':
                ed->mode = MODE_COMMAND;
                cmd_len = 0;
                cmd_buffer[0] = '\0';
                break;
            case 'h':
            case 1003:
                editor_move_cursor(ed, 0, -1);
                break;
            case 'l':
            case 1002:
                editor_move_cursor(ed, 0, 1);
                break;
            case 'k':
            case 1000:
                editor_move_cursor(ed, -1, 0);
                break;
            case 'j':
            case 1001:
                editor_move_cursor(ed, 1, 0);
                break;
            case 'G':
                ed->cursor_row = ed->buffer->num_lines - 1;
                ed->cursor_col = 0;
                break;
            case 'g':
                ed->cursor_row = 0;
                ed->cursor_col = 0;
                break;
        }
    } else if (ed->mode == MODE_INSERT) {
        if (key == 27) {
            ed->mode = MODE_NORMAL;
        } else if (key == '\n') {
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
            ((char *)buffer_get_line(ed->buffer, ed->cursor_row))[ed->cursor_col] = '\0';
            
            ed->cursor_row++;
            ed->cursor_col = 0;
        } else if (key == '\b' || key == 127) {
            editor_delete_char(ed);
        } else if (key > 31 && key < 127) {
            editor_insert_char(ed, (char)key);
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
