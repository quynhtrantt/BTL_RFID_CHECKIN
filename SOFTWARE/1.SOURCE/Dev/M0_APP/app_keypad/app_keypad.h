#ifndef APP_KEYPAD_H
#define APP_KEYPAD_H

#include <stdbool.h>
#include <stdint.h>

#define KEYPAD_PASS_MAX 16U

typedef enum
{
    APP_PASSWORD_WAITING,
    APP_PASSWORD_COMPLETE,
    APP_PASSWORD_INVALID
} AppPasswordStatus_t;

void App_Keypad_Init(void);
void App_Keypad_Task(void);
void App_Keypad_ClearEvents(void);
uint32_t App_Keypad_ActivityCount(void);
char App_Keypad_GetKey(void);
void App_Keypad_BeginPassword(uint8_t size);
void App_Keypad_ClearPassword(void);
AppPasswordStatus_t App_Keypad_PasswordTask(void);
AppPasswordStatus_t App_Keypad_PasswordStatus(void);
const char *App_Keypad_PasswordValue(void);
const char *App_Keypad_PasswordDisplay(void);

void App_Keypad_FreeRtos(void *pvParameters);

#endif
