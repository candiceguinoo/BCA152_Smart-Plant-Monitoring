#include <stdio.h>
#include "json_text.h"

int json_escape(const char *in, char *out, size_t out_len)
{
    if (in == NULL || out == NULL || out_len == 0) {
        return -1;
    }

    size_t o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p != '\0'; p++) {
        char tmp[8];
        size_t n;

        switch (*p) {
        case '"':  tmp[0] = '\\'; tmp[1] = '"';  n = 2; break;
        case '\\': tmp[0] = '\\'; tmp[1] = '\\'; n = 2; break;
        case '\n': tmp[0] = '\\'; tmp[1] = 'n';  n = 2; break;
        case '\r': tmp[0] = '\\'; tmp[1] = 'r';  n = 2; break;
        case '\t': tmp[0] = '\\'; tmp[1] = 't';  n = 2; break;
        default:
            if (*p < 0x20) {
                snprintf(tmp, sizeof tmp, "\\u%04x", (unsigned)*p);
                n = 6;
            } else {
                tmp[0] = (char)*p;
                n = 1;
            }
            break;
        }

        if (o + n >= out_len) {          /* keep room for the terminator */
            out[o] = '\0';
            return -1;
        }
        for (size_t i = 0; i < n; i++) {
            out[o++] = tmp[i];
        }
    }
    out[o] = '\0';
    return (int)o;
}