#include "editor.h"
#include <stdlib.h>
#include <string.h>

int editor_yank_lines(Editor *ed, size_t start, size_t count)
{
    size_t i;
    char **new_yank;
    const char *line;

    if (!ed || !ed->buffer || count == 0)
        return -1;
    if (start >= ed->buffer->num_lines)
        return -1;
    if (start + count > ed->buffer->num_lines)
        count = ed->buffer->num_lines - start;

    new_yank = (char **)malloc(sizeof(char *) * count);
    if (!new_yank)
        return -1;

    for (i = 0; i < count; i++) {
        line = buffer_get_line(ed->buffer, start + i);
        new_yank[i] = (char *)malloc(strlen(line) + 1);
        if (!new_yank[i]) {
            size_t j;
            for (j = 0; j < i; j++) free(new_yank[j]);
            free(new_yank);
            return -1;
        }
        strcpy(new_yank[i], line);
    }

    /* free previous yank */
    if (ed->yank_lines) {
        for (i = 0; i < ed->yank_count; i++) free(ed->yank_lines[i]);
        free(ed->yank_lines);
    }
    ed->yank_lines = new_yank;
    ed->yank_count = count;
    /* clear char yank */
    if (ed->yank_chars) { free(ed->yank_chars); ed->yank_chars = NULL; ed->yank_chars_len = 0; }
    return 0;
}

int editor_paste_after(Editor *ed, size_t after)
{
    size_t i;
    if (!ed)
        return -1;
    /* if char yank exists, paste chars into current line */
    if (ed->yank_chars && ed->yank_chars_len > 0) {
        return editor_paste_chars(ed, after, 0);
    }

    if (!ed->yank_lines || ed->yank_count == 0)
        return -1;
    if (after > ed->buffer->num_lines)
        after = ed->buffer->num_lines;

    for (i = 0; i < ed->yank_count; i++) {
        buffer_insert_line(ed->buffer, after + i + 1, ed->yank_lines[i]);
    }
    return 0;
}

int editor_yank_chars(Editor *ed, size_t srow, size_t scol, size_t erow, size_t ecol)
{
    size_t i;
    size_t total = 0;
    char *buf;
    const char *line;

    if (!ed || !ed->buffer)
        return -1;
    if (srow > erow || (srow == erow && scol > ecol))
        return -1;
    
    /* compute total length */
    for (i = srow; i <= erow; i++) {
        line = buffer_get_line(ed->buffer, i);
        if (i == srow && i == erow) {
            if (ecol > strlen(line)) ecol = strlen(line);
            if (scol > strlen(line)) scol = strlen(line);
            total += (ecol - scol);
        } else if (i == srow) {
            if (scol > strlen(line)) scol = strlen(line);
            total += strlen(line) - scol;
        } else if (i == erow) {
            if (ecol > strlen(line)) ecol = strlen(line);
            total += ecol;
        } else {
            total += strlen(line);
            /* include newline markers? We'll include '\n' between lines */
            total += 1;
        }
    }

    buf = (char *)malloc(total + 1);
    if (!buf)
        return -1;

    buf[0] = '\0';
    for (i = srow; i <= erow; i++) {
        line = buffer_get_line(ed->buffer, i);
        if (i == srow && i == erow) {
            strncat(buf, line + scol, ecol - scol);
        } else if (i == srow) {
            strncat(buf, line + scol, strlen(line) - scol);
            strcat(buf, "\n");
        } else if (i == erow) {
            strncat(buf, line, ecol);
        } else {
            strcat(buf, line);
            strcat(buf, "\n");
        }
    }

    /* free previous char yank */
    if (ed->yank_chars) free(ed->yank_chars);
    ed->yank_chars = buf;
    ed->yank_chars_len = total;
    /* clear linewise yank */
    if (ed->yank_lines) { for (i=0;i<ed->yank_count;i++) free(ed->yank_lines[i]); free(ed->yank_lines); ed->yank_lines=NULL; ed->yank_count=0; }
    return 0;
}

int editor_delete_range(Editor *ed, size_t srow, size_t scol, size_t erow, size_t ecol)
{
    size_t i;
    char *start_line, *end_line;

    if (!ed || !ed->buffer)
        return -1;
    if (srow > erow || (srow == erow && scol > ecol))
        return -1;

    if (srow == erow) {
        /* single-line delete */
        char *line = (char *)buffer_get_line(ed->buffer, srow);
        size_t len = strlen(line);
        if (scol > len) scol = len;
        if (ecol > len) ecol = len;
        memmove(line + scol, line + ecol, len - ecol + 1);
        return 0;
    }

    /* multi-line: keep prefix of start_line and suffix of end_line, remove middle lines */
    start_line = (char *)buffer_get_line(ed->buffer, srow);
    end_line = (char *)buffer_get_line(ed->buffer, erow);
    if (scol > strlen(start_line)) scol = strlen(start_line);
    if (ecol > strlen(end_line)) ecol = strlen(end_line);

    /* create new line = prefix + suffix */
    {
        size_t newlen = scol + (strlen(end_line) - ecol);
        char *newline = (char *)malloc(newlen + 1);
        if (!newline) return -1;
        memcpy(newline, start_line, scol);
        memcpy(newline + scol, end_line + ecol, strlen(end_line) - ecol);
        newline[newlen] = '\0';

        /* replace start_line with newline */
        free((void*)ed->buffer->lines[srow]);
        ed->buffer->lines[srow] = newline;
    }

    /* delete lines srow+1 .. erow inclusive */
    for (i = srow + 1; i <= erow; i++) {
        buffer_delete_line(ed->buffer, srow + 1); /* after replacing, lines shift */
    }
    return 0;
}

int editor_paste_chars(Editor *ed, size_t row, size_t col)
{
    size_t i;
    const char *p;
    char *line;
    size_t len;

    if (!ed || !ed->yank_chars)
        return -1;

    /* if yank contains no newline, insert into line at col */
    if (strchr(ed->yank_chars, '\n') == NULL) {
        line = (char *)buffer_get_line(ed->buffer, row);
        len = strlen(line);
        if (col > len) col = len;
        /* expand line */
        {
            char *newl = (char *)malloc(len + ed->yank_chars_len + 1);
            if (!newl) return -1;
            memcpy(newl, line, col);
            memcpy(newl + col, ed->yank_chars, ed->yank_chars_len);
            memcpy(newl + col + ed->yank_chars_len, line + col, len - col + 1);
            free((void*)ed->buffer->lines[row]);
            ed->buffer->lines[row] = newl;
        }
        return 0;
    }

    /* otherwise, split yank by lines and insert after row */
    /* simple approach: create temp copy and split on \n */
    p = ed->yank_chars;
    i = 0;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t partlen = nl ? (size_t)(nl - p) : strlen(p);
        char *part = (char *)malloc(partlen + 1);
        if (!part) return -1;
        memcpy(part, p, partlen);
        part[partlen] = '\0';
        buffer_insert_line(ed->buffer, row + i + 1, part);
        free(part);
        if (!nl) break;
        p = nl + 1;
        i++;
    }
    return 0;
}
