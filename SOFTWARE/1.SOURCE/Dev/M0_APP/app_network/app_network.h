#ifndef APP_NETWORK_H
#define APP_NETWORK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
    NETWORK_SCAN_ACCEPTED,
    NETWORK_SCAN_UNKNOWN,
    NETWORK_SCAN_UNSUPPORTED,
    NETWORK_SCAN_RTC_ERROR
} NetworkScanResult_t;

bool App_Network_Init(void);
void App_Network_Task(void);
void App_Network_FreeRtos(void *argument);
bool App_Network_QueueScan(const uint8_t *uid, uint8_t size, const char *name,
                          NetworkScanResult_t result, uint32_t rtc_seconds, bool rtc_valid);
/* Task context only: Command is the sole USART1 log consumer. */
bool App_Network_PopLog(char *text, size_t capacity);

#endif
