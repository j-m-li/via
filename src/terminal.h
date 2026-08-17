/* Terminal control and input handling */
#ifndef VIA_TERMINAL_H
#define VIA_TERMINAL_H

#include <stddef.h>

typedef struct {
    int rows;
    int cols;
} TerminalSize;

int terminal_init(void);
int terminal_cleanup(void);
int terminal_get_size(TerminalSize *size);
int terminal_read_key(int *key);
void terminal_clear(void);
void terminal_clear_line(void);
void terminal_move_cursor(int row, int col);
void terminal_write(const char *str, size_t len);
void terminal_hide_cursor(void);
void terminal_show_cursor(void);

/* Convert key value to UTF-8 bytes; returns number of bytes */
int terminal_key_to_utf8(int key, unsigned char *buf);

#endif
