#include "network_protocol.h"
#include <string.h>

void NetworkProtocol_Reset(NetworkProtocol_t *parser)
{
    memset(parser, 0, sizeof(*parser));
}

static bool station_ip(const char *text)
{
    unsigned nonzero = 0;
    for (unsigned part = 0; part < 4U; part++)
    {
        unsigned value = 0, digits = 0;
        while (*text >= '0' && *text <= '9')
        {
            value = value * 10U + (unsigned)(*text++ - '0');
            if (++digits > 3U || value > 255U) return false;
        }
        if (digits == 0U) return false;
        nonzero |= value;
        if (*text++ != (part == 3U ? '"' : '.')) return false;
    }
    return nonzero != 0U && *text == 0;
}

static void finish_at_line(NetworkProtocol_t *p)
{
    p->line[p->length] = 0;
    if (!p->line_overflow)
    {
        if (!strcmp(p->line, "OK")) p->flags |= NETWORK_REPLY_OK;
        else if (!strcmp(p->line, "SEND OK")) p->flags |= NETWORK_REPLY_SEND_OK;
        else if (!strcmp(p->line, "ERROR") || !strcmp(p->line, "FAIL") ||
                 !strcmp(p->line, "SEND FAIL") || !strncmp(p->line, "busy", 4U) ||
                 !strcmp(p->line, "link is not valid")) p->flags |= NETWORK_REPLY_ERROR;
        else if (!strcmp(p->line, "CLOSED")) p->flags |= NETWORK_REPLY_CLOSED;
        else if (!strcmp(p->line, "ready")) p->flags |= NETWORK_REPLY_RESET;
        else if (!strcmp(p->line, "WIFI DISCONNECT")) p->flags |= NETWORK_REPLY_OFFLINE;
        else if (!strncmp(p->line, "+CWJAP:\"", 8U) && p->line[8] != '"' &&
                 strchr(p->line + 8, '"') != NULL) p->wifi_ap = true;
        else if (!strncmp(p->line, "+CIFSR:STAIP,\"", 14U)) p->wifi_ip = station_ip(p->line + 14);
        else if (!strncmp(p->line, "STATUS:", 7U) && p->length == 8U &&
                 p->line[7] >= '0' && p->line[7] <= '5') p->wifi_status = (uint8_t)(p->line[7] - '0');
    }
    p->length = 0;
    p->line_overflow = false;
}

static void http_byte(NetworkProtocol_t *p, uint8_t byte)
{
    if (byte == '\n')
    {
        p->http_line[p->http_length] = 0;
        if (p->http_status == 0U && !p->http_overflow && p->http_length >= 12U &&
            (!strncmp(p->http_line, "HTTP/1.1 ", 9U) || !strncmp(p->http_line, "HTTP/1.0 ", 9U)))
        {
            unsigned code = 0;
            bool valid = true;
            for (unsigned i = 9U; i < 12U; i++)
            {
                if (p->http_line[i] < '0' || p->http_line[i] > '9') valid = false;
                code = code * 10U + (unsigned)(p->http_line[i] - '0');
            }
            if (valid && code >= 100U && code <= 599U &&
                (p->http_length == 12U || p->http_line[12] == ' '))
            {
                p->http_status = (uint16_t)code;
            }
        }
        p->http_length = 0;
        p->http_overflow = false;
    }
    else if (byte != '\r')
    {
        if (p->http_length + 1U < sizeof(p->http_line)) p->http_line[p->http_length++] = (char)byte;
        else p->http_overflow = true;
    }
}

void NetworkProtocol_Feed(NetworkProtocol_t *p, uint8_t byte)
{
    if (p->payload_left != 0U)
    {
        p->payload_left--;
        http_byte(p, byte);
        return;
    }
    if (byte == '>' && p->length == 0U)
    {
        p->flags |= NETWORK_REPLY_PROMPT;
        return;
    }
    /* ESP sends a space after the prompt; it is not part of the next AT line. */
    if (byte == ' ' && p->length == 0U) return;
    if (byte == '\r') return;
    if (byte == '\n')
    {
        finish_at_line(p);
        return;
    }
    if (byte == ':' && p->length > 5U && !p->line_overflow &&
        !memcmp(p->line, "+IPD,", 5U))
    {
        uint32_t length = 0;
        for (unsigned i = 5U; i < p->length; i++)
        {
            if (p->line[i] < '0' || p->line[i] > '9' || length > 6553U)
            {
                p->flags |= NETWORK_REPLY_ERROR;
                p->length = 0;
                return;
            }
            length = length * 10U + (unsigned)(p->line[i] - '0');
        }
        if (length > 65535U) p->flags |= NETWORK_REPLY_ERROR;
        else p->payload_left = length;
        p->length = 0;
        return;
    }
    if (p->length + 1U < sizeof(p->line)) p->line[p->length++] = (char)byte;
    else p->line_overflow = true;
}
