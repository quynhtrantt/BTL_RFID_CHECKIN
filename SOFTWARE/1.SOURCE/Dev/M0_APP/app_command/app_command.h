#ifndef M0_APP_APP_COMMAND_APP_COMMAND_H_
#define M0_APP_APP_COMMAND_APP_COMMAND_H_

#include <stdbool.h>

bool App_Command_Init(void);
void App_Command_Task(void);
int App_Command_Printf(const char *format, ...);
void App_Command_FreeRtos(void *pvParameters);

#endif
