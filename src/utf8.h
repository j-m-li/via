#ifndef VIA_UTF8_H
#define VIA_UTF8_H

#include <stddef.h>
#include <stdint.h>

/* UTF-8 character handling utilities */

/* Get the length in bytes of a UTF-8 character starting at the given byte */
size_t utf8_char_len(const unsigned char *c);

/* Get the number of Unicode characters (not bytes) in a UTF-8 string */
size_t utf8_strlen(const char *s);

/* Get byte index of the n-th Unicode character in a UTF-8 string */
size_t utf8_char_index(const char *s, size_t char_index);

/* Get the Unicode character index at a given byte position */
size_t utf8_byte_to_char_index(const char *s, size_t byte_index);

/* Check if a byte is a valid continuation byte of a UTF-8 sequence */
int utf8_is_continuation(unsigned char c);

/* Check if a byte is the start of a UTF-8 sequence (or ASCII) */
int utf8_is_start(unsigned char c);

/* Get the number of bytes in a UTF-8 character from its first byte */
int utf8_num_bytes(unsigned char first_byte);

/* Copy a UTF-8 character from src to dst; returns bytes copied */
size_t utf8_copy_char(char *dst, const char *src, size_t dst_len);

#endif
