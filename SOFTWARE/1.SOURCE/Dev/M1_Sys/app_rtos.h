#ifndef APP_RTOS_H
#define APP_RTOS_H

#include <stdint.h>

extern volatile uint32_t rtos_heartbeat;
extern volatile uint32_t rtos_system_stack_free;
extern volatile uint32_t rtos_fault_code;
extern volatile uint32_t rtos_fault_line;
extern const char *volatile rtos_fault_file;

void App_RTOS_Start(void);
void App_RTOS_AssertFailed(const char *file, uint32_t line);

#endif
