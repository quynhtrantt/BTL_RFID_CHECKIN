#include "esp_trace.h"
#include "stm32f1xx_hal.h"
#include <string.h>

static EspTraceChunk_t chunks[ESP_TRACE_SLOTS];
static uint8_t head, tail, count;
static uint32_t lost_tx, lost_rx;

void EspTrace_Init(void)
{
    memset(chunks, 0, sizeof(chunks));
    head = tail = count = 0U;
    lost_tx = lost_rx = 0U;
}

bool EspTrace_CanWriteTx(uint16_t length)
{
    unsigned needed = (length + ESP_TRACE_CHUNK_SIZE - 1U) / ESP_TRACE_CHUNK_SIZE;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    bool fits = needed <= ESP_TRACE_SLOTS - count;
    __set_PRIMASK(mask);
    return fits;
}

bool EspTrace_WriteTx(const uint8_t *data, uint16_t length)
{
    if (data == NULL || length == 0U) return false;
    unsigned needed = (length + ESP_TRACE_CHUNK_SIZE - 1U) / ESP_TRACE_CHUNK_SIZE;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (needed > ESP_TRACE_SLOTS - count)
    {
        lost_tx += length;
        __set_PRIMASK(mask);
        return false;
    }
    uint8_t start = head;
    /* Reserve in order, but copy outside the IRQ mask. A zero length is unpublished. */
    for (unsigned i = 0; i < needed; i++)
    {
        chunks[head].direction = ESP_TRACE_TX;
        chunks[head].length = 0U;
        head = (uint8_t)((head + 1U) % ESP_TRACE_SLOTS);
        count++;
    }
    __set_PRIMASK(mask);
    uint16_t offset = 0U;
    for (unsigned i = 0; i < needed; i++)
    {
        EspTraceChunk_t *chunk = &chunks[(start + i) % ESP_TRACE_SLOTS];
        uint16_t n = length - offset;
        if (n > ESP_TRACE_CHUNK_SIZE) n = ESP_TRACE_CHUNK_SIZE;
        memcpy(chunk->data, data + offset, n);
        mask = __get_PRIMASK();
        __disable_irq();
        chunk->length = (uint8_t)n;
        __set_PRIMASK(mask);
        offset += n;
    }
    return true;
}

void EspTrace_WriteRx(uint8_t byte)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (count != 0U)
    {
        EspTraceChunk_t *last = &chunks[(head + ESP_TRACE_SLOTS - 1U) % ESP_TRACE_SLOTS];
        if (last->direction == ESP_TRACE_RX && last->length > 0U && last->length < ESP_TRACE_CHUNK_SIZE)
        {
            last->data[last->length++] = byte;
            __set_PRIMASK(mask);
            return;
        }
    }
    if (count == ESP_TRACE_SLOTS) lost_rx++;
    else
    {
        chunks[head].direction = ESP_TRACE_RX;
        chunks[head].data[0] = byte;
        chunks[head].length = 1U;
        head = (uint8_t)((head + 1U) % ESP_TRACE_SLOTS);
        count++;
    }
    __set_PRIMASK(mask);
}

bool EspTrace_Pop(EspTraceChunk_t *chunk)
{
    if (chunk == NULL) return false;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (count == 0U || chunks[tail].length == 0U)
    {
        __set_PRIMASK(mask);
        return false;
    }
    *chunk = chunks[tail];
    tail = (uint8_t)((tail + 1U) % ESP_TRACE_SLOTS);
    count--;
    __set_PRIMASK(mask);
    return true;
}

bool EspTrace_TakeLost(uint32_t *tx, uint32_t *rx)
{
    if (tx == NULL || rx == NULL) return false;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    *tx = lost_tx; *rx = lost_rx;
    lost_tx = lost_rx = 0U;
    __set_PRIMASK(mask);
    return *tx != 0U || *rx != 0U;
}
