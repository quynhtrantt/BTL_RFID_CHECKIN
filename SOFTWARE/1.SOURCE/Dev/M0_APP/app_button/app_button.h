#ifndef APP_BUTTON_H
#define APP_BUTTON_H

#include <stdbool.h>

void App_Button_Init(void);
void App_Button_Task(void);
bool App_Button_IsPressed(void);
bool App_Button2_IsPressed(void);
bool App_ButtonLock_IsPressed(void);
void App_Button_FreeRtos (void*pvParameters);

#endif
