#ifndef NETWORK_TRACE_H
#define NETWORK_TRACE_H
#include <stddef.h>
#include <stdint.h>

/* Returns zero rather than truncating; TX=1, RX=2. */
size_t NetworkTrace_Format(uint8_t direction, const uint8_t *bytes, size_t length,
                           char *output, size_t capacity);
#endif
