/* Buffer implementation */
#include "buffer.h"
#include "utf8.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Buffer* buffer_new(void)
{
    Buffer *buf;
    buf = (Buffer *)malloc(sizeof(Buffer));
    if (!buf)
        return NULL;
    
    buf->capacity = 16;
    buf->lines = (char **)malloc(buf->capacity * sizeof(char *));
    if (!buf->lines) {
        free(buf);
        return NULL;
    }
    
    buf->lines[0] = (char *)malloc(1);
    if (!buf->lines[0]) {
        free(buf->lines);
        free(buf);
        return NULL;
    }
    buf->lines[0][0] = '\0';
    
    buf->num_lines = 1;
    buf->modified = 0;
    
    return buf;
}

void buffer_free(Buffer *buf)
{
    size_t i;
    if (!buf)
        return;
    for (i = 0; i < buf->num_lines; i++) {
        free(buf->lines[i]);
    }
    free(buf->lines);
    free(buf);
}

static char* buffer_resize_line(char *line, size_t old_len, size_t new_len)
{
    char *new_line;
    new_line = (char *)realloc(line, new_len + 1);
    if (!new_line)
        return NULL;
    if (new_len > old_len)
        memset(new_line + old_len, 0, new_len - old_len + 1);
    new_line[new_len] = '\0';
    return new_line;
}

void buffer_insert_char(Buffer *buf, size_t line, size_t col, char ch)
{
    size_t len;
    size_t i;
    char *new_line;
    
    if (!buf || line >= buf->num_lines)
        return;
    
    len = strlen(buf->lines[line]);
    if (col > len)
        col = len;
    
    new_line = buffer_resize_line(buf->lines[line], len, len + 1);
    if (!new_line)
        return;
    
    for (i = len; i > col; i--)
        new_line[i] = new_line[i - 1];
    new_line[col] = ch;
    
    buf->lines[line] = new_line;
    buf->modified = 1;
}

void buffer_delete_char(Buffer *buf, size_t line, size_t col)
{
    size_t len;
    size_t i;
    
    if (!buf || line >= buf->num_lines)
        return;
    
    len = strlen(buf->lines[line]);
    if (col >= len)
        return;
    
    for (i = col; i < len; i++)
        buf->lines[line][i] = buf->lines[line][i + 1];
    
    buf->modified = 1;
}

void buffer_insert_line(Buffer *buf, size_t line, const char *text)
{
    size_t i;
    char *new_line;
    char **new_lines;
    
    if (!buf || line > buf->num_lines)
        return;
    
    if (buf->num_lines >= buf->capacity) {
        buf->capacity *= 2;
        new_lines = (char **)realloc(buf->lines, buf->capacity * sizeof(char *));
        if (!new_lines)
            return;
        buf->lines = new_lines;
    }
    
    new_line = (char *)malloc(strlen(text) + 1);
    if (!new_line)
        return;
    strcpy(new_line, text);
    
    for (i = buf->num_lines; i > line; i--)
        buf->lines[i] = buf->lines[i - 1];
    
    buf->lines[line] = new_line;
    buf->num_lines++;
    buf->modified = 1;
}

void buffer_delete_line(Buffer *buf, size_t line)
{
    size_t i;

    if (!buf || line >= buf->num_lines)
        return;

    if (buf->num_lines == 1) {
        /* keep a single empty line to avoid zero-line buffers */
        free(buf->lines[0]);
        buf->lines[0] = (char *)malloc(1);
        if (buf->lines[0])
            buf->lines[0][0] = '\0';
        buf->num_lines = 1;
        buf->modified = 1;
        return;
    }

    free(buf->lines[line]);
    for (i = line; i < buf->num_lines - 1; i++)
        buf->lines[i] = buf->lines[i + 1];

    buf->num_lines--;
    buf->modified = 1;
}

const char* buffer_get_line(Buffer *buf, size_t line)
{
    if (!buf || line >= buf->num_lines)
        return "";
    return buf->lines[line];
}

size_t buffer_get_line_length(Buffer *buf, size_t line)
{
    if (!buf || line >= buf->num_lines)
        return 0;
    return strlen(buf->lines[line]);
}

size_t buffer_get_line_display_width(Buffer *buf, size_t line)
{
    if (!buf || line >= buf->num_lines)
        return 0;
    return utf8_strlen(buf->lines[line]);
}

int buffer_load_file(Buffer *buf, const char *filename)
{
    FILE *f;
    char line_buffer[4096];
    
    if (!buf || !filename)
        return -1;
    
    f = fopen(filename, "rb");
    if (!f)
        return -1;
    
    buf->num_lines = 0;
    while (fgets(line_buffer, sizeof(line_buffer), f)) {
        size_t len = strlen(line_buffer);
        if (len > 0 && line_buffer[len - 1] == '\n') {
            line_buffer[len - 1] = '\0';
            len--;
        }
        if (len > 0 && line_buffer[len - 1] == '\r') {
            line_buffer[len - 1] = '\0';
        }
        buffer_insert_line(buf, buf->num_lines, line_buffer);
    }
    
    fclose(f);
    if (buf->num_lines == 0)
        buffer_insert_line(buf, 0, "");
    
    buf->modified = 0;
    return 0;
}

int buffer_save_file(Buffer *buf, const char *filename)
{
    FILE *f;
    size_t i;
    
    if (!buf || !filename)
        return -1;
    
    f = fopen(filename, "wb");
    if (!f)
        return -1;
    
    for (i = 0; i < buf->num_lines; i++) {
        fputs(buf->lines[i], f);
        fputc('\n', f);
    }
    
    fclose(f);
    buf->modified = 0;
    return 0;
}
