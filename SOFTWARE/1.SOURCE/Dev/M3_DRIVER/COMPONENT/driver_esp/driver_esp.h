#ifndef DRIVER_ESP_H
#define DRIVER_ESP_H

#include <stdbool.h>
#include <stdint.h>

bool Driver_ESP_Init(void *uart);
void Driver_ESP_Task(void);
bool Driver_ESP_Send(const uint8_t *data, uint16_t length);
bool Driver_ESP_Busy(void);
int Driver_ESP_ReadByte(uint8_t *value);
void Driver_ESP_ResetIO(void);
uint32_t Driver_ESP_RxCount(void);
uint32_t Driver_ESP_ErrorBits(void);
void Driver_ESP_ClearDiagnostics(void);
void Driver_ESP_RxComplete(void *uart);
void Driver_ESP_TxComplete(void *uart);
void Driver_ESP_Error(void *uart);

#endif
