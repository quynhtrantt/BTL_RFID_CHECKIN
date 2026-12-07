#ifndef ESP_TRACE_H
#define ESP_TRACE_H

#include <stdbool.h>
#include <stdint.h>

#define ESP_TRACE_TX 1U
#define ESP_TRACE_RX 2U
#define ESP_TRACE_CHUNK_SIZE 32U
#define ESP_TRACE_SLOTS 20U

typedef struct
{
    uint8_t direction, length;
    uint8_t data[ESP_TRACE_CHUNK_SIZE];
} EspTraceChunk_t;

void EspTrace_Init(void);
bool EspTrace_CanWriteTx(uint16_t length);
bool EspTrace_WriteTx(const uint8_t *data, uint16_t length);
void EspTrace_WriteRx(uint8_t byte);
bool EspTrace_Pop(EspTraceChunk_t *chunk);
bool EspTrace_TakeLost(uint32_t *tx, uint32_t *rx);

#endif
