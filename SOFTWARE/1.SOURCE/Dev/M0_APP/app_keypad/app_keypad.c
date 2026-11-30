#include "app_keypad.h"
#include "app_clock.h"
#include "bsp_keypad.h"
#include "FreeRTOS.h"
#include "task.h"

#include <string.h>

#define KEYPAD_DEBOUNCE_MS 30U

static char event;
static char raw;
static char stable;
static uint32_t changed;
static uint32_t activity_count;
static char password[KEYPAD_PASS_MAX + 1];
static char stars[KEYPAD_PASS_MAX + 1];
static uint8_t password_length;
static uint8_t password_size;
static bool password_overflow;
static AppPasswordStatus_t password_status;

void App_Keypad_ClearPassword(void)
{
    memset(password, 0, sizeof(password));
    password_length = 0;
    password_overflow = false;
    password_status = APP_PASSWORD_WAITING;
}

void App_Keypad_ClearEvents(void)
{
    event = 0;
}

void App_Keypad_Init(void)
{
    BSP_Keypad_Init();
    raw = 0;
    stable = 0;
    changed = App_Clock_Millis();
    activity_count = 0;
    password_size = KEYPAD_PASS_MAX;
    App_Keypad_ClearEvents();
    App_Keypad_ClearPassword();
}

void App_Keypad_FreeRtos(void *pvParameters)
{
	  (void)pvParameters;

	    for (;;)
	    {
	        App_Keypad_Task();

	        vTaskDelay(10);
	    }
}

void App_Keypad_Task(void)
{
    char key = BSP_Keypad_Scan();
    uint32_t now = App_Clock_Millis();
    if (key != raw)
    {
        raw = key;
        changed = now;
    }
    if ((uint32_t)(now - changed) >= KEYPAD_DEBOUNCE_MS && stable != raw)
    {
        stable = raw;
        if (stable)
        {
            activity_count++;
            event = stable;
        }
    }
}

uint32_t App_Keypad_ActivityCount(void)
{
    return activity_count;
}

char App_Keypad_GetKey(void)
{
    char key = event;
    event = 0;
    return key;
}

void App_Keypad_BeginPassword(uint8_t size)
{
    App_Keypad_ClearEvents();
    App_Keypad_ClearPassword();
    password_size = size;
    if (size == 0 || size > KEYPAD_PASS_MAX)
    {
        password_status = APP_PASSWORD_INVALID;
    }
}

AppPasswordStatus_t App_Keypad_PasswordTask(void)
{
    if (password_status != APP_PASSWORD_WAITING)
    {
        return password_status;
    }
    char key = App_Keypad_GetKey();
    if (key == '#')
    {
        if (!password_overflow && password_length == password_size)
        {
            password_status = APP_PASSWORD_COMPLETE;
        }
        else
        {
            password_status = APP_PASSWORD_INVALID;
        }
    }
    else if (key == '*')
    {
        App_Keypad_ClearPassword();
    }
    else if (key >= '0' && key <= '9')
    {
        if (password_length < password_size)
        {
            password[password_length++] = key;
        }
        else
        {
            password_overflow = true;
        }
    }
    return password_status;
}

AppPasswordStatus_t App_Keypad_PasswordStatus(void)
{
    return password_status;
}

const char *App_Keypad_PasswordValue(void)
{
    if (password_status != APP_PASSWORD_COMPLETE)
    {
        return NULL;
    }
    return password;
}

const char *App_Keypad_PasswordDisplay(void)
{
    if (password_overflow)
    {
        return "Qua dai! * Xoa";
    }
    memset(stars, '*', password_length);
    stars[password_length] = 0;
    return stars;
}
