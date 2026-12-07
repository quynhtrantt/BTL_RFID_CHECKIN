#include "bsp_esp.h"
#include "board.h"
#include "driver_esp.h"

bool BSP_ESP_Init(void) { return Driver_ESP_Init(&huart2); }
void BSP_ESP_Task(void) { Driver_ESP_Task(); }
bool BSP_ESP_Send(const uint8_t *data, uint16_t length) { return Driver_ESP_Send(data, length); }
bool BSP_ESP_Busy(void) { return Driver_ESP_Busy(); }
int BSP_ESP_ReadByte(uint8_t *value) { return Driver_ESP_ReadByte(value); }
void BSP_ESP_ResetIO(void) { Driver_ESP_ResetIO(); }
uint32_t BSP_ESP_RxCount(void) { return Driver_ESP_RxCount(); }
uint32_t BSP_ESP_ErrorBits(void) { return Driver_ESP_ErrorBits(); }
void BSP_ESP_ClearDiagnostics(void) { Driver_ESP_ClearDiagnostics(); }
bool BSP_ESP_TracePop(EspTraceChunk_t *chunk) { return EspTrace_Pop(chunk); }
bool BSP_ESP_TraceLost(uint32_t *tx, uint32_t *rx) { return EspTrace_TakeLost(tx, rx); }
uint32_t BSP_ESP_Millis(void) { return HAL_GetTick(); }
bool BSP_ESP_LockOutput(void)
{
    return HAL_GPIO_ReadPin(LED_LOCK_PORT, LED_LOCK_PIN) == GPIO_PIN_SET;
}

uint32_t BSP_ESP_BootNonce(void)
{
    /* Per-boot discriminator, not a cryptographic random value. */
    return HAL_GetUIDw0() ^ HAL_GetUIDw1() ^ HAL_GetUIDw2() ^
           HAL_GetTick() ^ SysTick->VAL;
}
