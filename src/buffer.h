/* Header guards and includes */
#ifndef VIA_BUFFER_H
#define VIA_BUFFER_H

#include <stddef.h>

typedef struct {
    char **lines;
    size_t num_lines;
    size_t capacity;
    int modified;
} Buffer;

Buffer* buffer_new(void);
void buffer_free(Buffer *buf);
void buffer_insert_char(Buffer *buf, size_t line, size_t col, char ch);
void buffer_delete_char(Buffer *buf, size_t line, size_t col);
void buffer_insert_line(Buffer *buf, size_t line, const char *text);
void buffer_delete_line(Buffer *buf, size_t line);
const char* buffer_get_line(Buffer *buf, size_t line);
size_t buffer_get_line_length(Buffer *buf, size_t line);
size_t buffer_get_line_display_width(Buffer *buf, size_t line);
int buffer_load_file(Buffer *buf, const char *filename);
int buffer_save_file(Buffer *buf, const char *filename);

#endif
