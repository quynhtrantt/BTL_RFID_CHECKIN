#ifndef NETWORK_PROTOCOL_H
#define NETWORK_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#define NETWORK_REPLY_OK       0x01U
#define NETWORK_REPLY_ERROR    0x02U
#define NETWORK_REPLY_SEND_OK  0x04U
#define NETWORK_REPLY_PROMPT   0x08U
#define NETWORK_REPLY_CLOSED   0x10U
#define NETWORK_REPLY_RESET    0x20U
#define NETWORK_REPLY_OFFLINE  0x40U

typedef struct
{
    char line[96];
    char http_line[64];
    uint32_t payload_left;
    uint16_t http_status;
    uint8_t length, http_length, flags;
    uint8_t wifi_status;
    bool wifi_ap, wifi_ip;
    bool line_overflow, http_overflow;
} NetworkProtocol_t;

void NetworkProtocol_Reset(NetworkProtocol_t *parser);
void NetworkProtocol_Feed(NetworkProtocol_t *parser, uint8_t byte);

#endif
