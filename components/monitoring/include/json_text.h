#pragma once
#include <stddef.h>

/* Escapes text for use inside a JSON string (no surrounding quotes).
 * Quotes, backslashes and control characters are escaped; UTF-8 bytes pass through.
 * Returns the output length, or -1 if the input does not fit (out is still
 * NUL-terminated when out_len > 0) or an argument is invalid. */
int json_escape(const char *in, char *out, size_t out_len);