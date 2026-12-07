#ifndef BSP_ESP_H
#define BSP_ESP_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_trace.h"

bool BSP_ESP_Init(void);
void BSP_ESP_Task(void);
bool BSP_ESP_Send(const uint8_t *data, uint16_t length);
bool BSP_ESP_Busy(void);
int BSP_ESP_ReadByte(uint8_t *value);
void BSP_ESP_ResetIO(void);
uint32_t BSP_ESP_Millis(void);
bool BSP_ESP_LockOutput(void);
uint32_t BSP_ESP_BootNonce(void);
uint32_t BSP_ESP_RxCount(void);
uint32_t BSP_ESP_ErrorBits(void);
void BSP_ESP_ClearDiagnostics(void);
bool BSP_ESP_TracePop(EspTraceChunk_t *chunk);
bool BSP_ESP_TraceLost(uint32_t *tx, uint32_t *rx);

#endif
