/* Terminal control implementation */
#include "terminal.h"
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
    
    if (!key)
        return -1;
    
    nread = read(STDIN_FILENO, &c, 1);
    if (nread <= 0)
        return 0;
    
    if (c == '\x1b') {
        unsigned char seq[3];
        if (read(STDIN_FILENO, &seq[0], 1) > 0) {
            if (read(STDIN_FILENO, &seq[1], 1) > 0) {
                if (seq[0] == '[') {
                    switch (seq[1]) {
                        case 'A': *key = 1000; break;
                        case 'B': *key = 1001; break;
                        case 'C': *key = 1002; break;
                        case 'D': *key = 1003; break;
                        default: *key = c; break;
                    }
                }
            }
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
