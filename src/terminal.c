/* Terminal control implementation */
#include "terminal.h"
#include "utf8.h"
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

static struct termios original_termios;

int terminal_init(void)
{
    struct termios raw;
    
    if (tcgetattr(STDIN_FILENO, &original_termios) == -1)
        return -1;
    
    raw = original_termios;
    raw.c_iflag &= ~(ICRNL | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
        return -1;
    
    return 0;
}

int terminal_cleanup(void)
{
    return tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

int terminal_get_size(TerminalSize *size)
{
    struct winsize ws;
    
    if (!size)
        return -1;
    
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
        return -1;
    
    size->rows = ws.ws_row;
    size->cols = ws.ws_col;
    
    return 0;
}

int terminal_read_key(int *key)
{
    unsigned char c;
    ssize_t nread;
    unsigned char utf8_buf[4];
    int utf8_len;
    int i;

    if (!key)
        return -1;

    nread = read(STDIN_FILENO, &c, 1);
    if (nread <= 0)
        return 0;

    if (c == '\x1b') {
        unsigned char seq[2];
        ssize_t n1, n2;
        n1 = read(STDIN_FILENO, &seq[0], 1);
        if (n1 <= 0) {
            *key = c;
            return 1;
        }
        n2 = read(STDIN_FILENO, &seq[1], 1);
        if (n2 <= 0) {
            *key = c;
            return 1;
        }

        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': *key = 1000; break;
                case 'B': *key = 1001; break;
                case 'C': *key = 1002; break;
                case 'D': *key = 1003; break;
                default: *key = c; break;
            }
        } else {
            *key = c;
        }
    } else if ((c & 0x80) != 0) {
        /* UTF-8 multi-byte character */
        utf8_len = utf8_num_bytes(c);
        if (utf8_len < 1 || utf8_len > 4)
            utf8_len = 1;
        
        utf8_buf[0] = c;
        for (i = 1; i < utf8_len; i++) {
            nread = read(STDIN_FILENO, &utf8_buf[i], 1);
            if (nread <= 0) {
                utf8_len = i;
                break;
            }
        }
        
        /* Store UTF-8 bytes in key (use negative encoding for multi-byte) */
        if (utf8_len == 1) {
            *key = utf8_buf[0];
        } else if (utf8_len == 2) {
            *key = -(((int)utf8_buf[0] << 8) | utf8_buf[1]);
        } else if (utf8_len == 3) {
            *key = -(((int)utf8_buf[0] << 16) | ((int)utf8_buf[1] << 8) | utf8_buf[2]);
        } else if (utf8_len == 4) {
            *key = -(((int)utf8_buf[0] << 24) | ((int)utf8_buf[1] << 16) | 
                    ((int)utf8_buf[2] << 8) | utf8_buf[3]);
        } else {
            *key = utf8_buf[0];
        }
    } else {
        *key = c;
    }

    return 1;
}

void terminal_clear(void)
{
    write(STDOUT_FILENO, "\x1b[2J", 4);
}

void terminal_clear_line(void)
{
    write(STDOUT_FILENO, "\x1b[K", 3);
}

void terminal_move_cursor(int row, int col)
{
    char buf[32];
    sprintf(buf, "\x1b[%d;%dH", row + 1, col + 1);
    write(STDOUT_FILENO, buf, strlen(buf));
}

void terminal_write(const char *str, size_t len)
{
    if (str && len > 0)
        write(STDOUT_FILENO, str, len);
}

void terminal_hide_cursor(void)
{
    write(STDOUT_FILENO, "\x1b[?25l", 6);
}

void terminal_show_cursor(void)
{
    write(STDOUT_FILENO, "\x1b[?25h", 6);
}

int terminal_key_to_utf8(int key, unsigned char *buf)
{
    if (!buf)
        return 0;
    
    if (key >= 0) {
        if (key <= 0x7F) {
            buf[0] = (unsigned char)key;
            return 1;
        }
        return 0;
    }
    
    /* Multi-byte UTF-8 character encoded as negative */
    key = -key;
    
    if ((key & 0xFF000000) != 0) {
        /* 4-byte character */
        buf[0] = (unsigned char)((key >> 24) & 0xFF);
        buf[1] = (unsigned char)((key >> 16) & 0xFF);
        buf[2] = (unsigned char)((key >> 8) & 0xFF);
        buf[3] = (unsigned char)(key & 0xFF);
        return 4;
    } else if ((key & 0x00FF0000) != 0) {
        /* 3-byte character */
        buf[0] = (unsigned char)((key >> 16) & 0xFF);
        buf[1] = (unsigned char)((key >> 8) & 0xFF);
        buf[2] = (unsigned char)(key & 0xFF);
        return 3;
    } else if ((key & 0x0000FF00) != 0) {
        /* 2-byte character */
        buf[0] = (unsigned char)((key >> 8) & 0xFF);
        buf[1] = (unsigned char)(key & 0xFF);
        return 2;
    }
    
    return 0;
}
