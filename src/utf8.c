#include "utf8.h"
#include <string.h>

/* Return the byte length of a UTF-8 character */
size_t utf8_char_len(const unsigned char *c)
{
    if (!c)
        return 0;
    
    if ((*c & 0x80) == 0)
        return 1;
    else if ((*c & 0xE0) == 0xC0)
        return 2;
    else if ((*c & 0xF0) == 0xE0)
        return 3;
    else if ((*c & 0xF8) == 0xF0)
        return 4;
    else
        return 1;
}

/* Get the number of bytes from the first byte of a UTF-8 character */
int utf8_num_bytes(unsigned char first_byte)
{
    if ((first_byte & 0x80) == 0)
        return 1;
    else if ((first_byte & 0xE0) == 0xC0)
        return 2;
    else if ((first_byte & 0xF0) == 0xE0)
        return 3;
    else if ((first_byte & 0xF8) == 0xF0)
        return 4;
    else
        return 1;
}

/* Check if byte is a continuation byte (10xxxxxx) */
int utf8_is_continuation(unsigned char c)
{
    return (c & 0xC0) == 0x80;
}

/* Check if byte is the start of a UTF-8 sequence or ASCII */
int utf8_is_start(unsigned char c)
{
    return (c & 0xC0) != 0x80;
}

/* Count the number of Unicode characters in a UTF-8 string */
size_t utf8_strlen(const char *s)
{
    size_t count = 0;
    size_t i = 0;
    
    if (!s)
        return 0;
    
    while (s[i]) {
        if (utf8_is_start((unsigned char)s[i]))
            count++;
        i++;
    }
    
    return count;
}

/* Get byte index of the n-th Unicode character */
size_t utf8_char_index(const char *s, size_t char_index)
{
    size_t current_char = 0;
    size_t byte_index = 0;
    
    if (!s)
        return 0;
    
    while (s[byte_index] && current_char < char_index) {
        if (utf8_is_start((unsigned char)s[byte_index]))
            current_char++;
        byte_index++;
    }
    
    return byte_index;
}

/* Get the Unicode character index at a given byte position */
size_t utf8_byte_to_char_index(const char *s, size_t byte_index)
{
    size_t char_count = 0;
    size_t i = 0;
    
    if (!s)
        return 0;
    
    while (i < byte_index && s[i]) {
        if (utf8_is_start((unsigned char)s[i]))
            char_count++;
        i++;
    }
    
    return char_count;
}

/* Copy a UTF-8 character from src to dst; returns bytes copied */
size_t utf8_copy_char(char *dst, const char *src, size_t dst_len)
{
    size_t len;
    size_t i;
    
    if (!dst || !src || dst_len == 0)
        return 0;
    
    len = utf8_char_len((const unsigned char *)src);
    if (len > dst_len)
        len = dst_len;
    
    for (i = 0; i < len; i++)
        dst[i] = src[i];
    
    if (len < dst_len)
        dst[len] = '\0';
    
    return len;
}
