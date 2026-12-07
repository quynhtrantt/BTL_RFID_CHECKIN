#include "network_trace.h"
#include <string.h>

size_t NetworkTrace_Format(uint8_t direction, const uint8_t *bytes, size_t length,
                           char *output, size_t capacity)
{
    if ((direction != 1U && direction != 2U) || bytes == NULL || output == NULL || length == 0U) return 0U;
    size_t needed = 11U; /* Nine-byte prefix and CRLF. */
    for (size_t i = 0; i < length; i++)
    {
        uint8_t c = bytes[i];
        needed += c == '\r' || c == '\n' || c == '\t' || c == '\\' ? 2U :
                  c >= 0x20U && c <= 0x7EU ? 1U : 4U;
    }
    if (capacity <= needed) return 0U;
    memcpy(output, direction == 1U ? "[ESP TX] " : "[ESP RX] ", 9U);
    static const char hex[] = "0123456789ABCDEF";
    size_t at = 9U;
    for (size_t i = 0; i < length; i++)
    {
        uint8_t c = bytes[i];
        if (c == '\r' || c == '\n' || c == '\t' || c == '\\')
        {
            output[at++] = '\\';
            output[at++] = c == '\r' ? 'r' : c == '\n' ? 'n' : c == '\t' ? 't' : '\\';
        }
        else if (c >= 0x20U && c <= 0x7EU) output[at++] = (char)c;
        else
        {
            output[at++] = '\\'; output[at++] = 'x';
            output[at++] = hex[c >> 4]; output[at++] = hex[c & 15U];
        }
    }
    output[at++] = '\r'; output[at++] = '\n'; output[at] = 0;
    return at;
}
