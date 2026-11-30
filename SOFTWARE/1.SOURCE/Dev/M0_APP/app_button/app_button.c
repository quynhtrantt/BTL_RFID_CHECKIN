#include "app_button.h"
#include "bsp_button.h"
#include "app_clock.h"
#include "app_doorlock.h"
#include "FreeRTOS.h"
#include "task.h"

#define BUTTON_DEBOUNCE_MS 50U

typedef struct
{
    bool raw;
    bool stable;
    bool event;
    uint32_t changed;
} Button_t;

static Button_t button1;
static Button_t button2;
static Button_t buttonlock;

void App_Button_Init(void)
{
    BSP_Button_Init();
    button1 = (Button_t){0};
    button2 = (Button_t){0};
    buttonlock = (Button_t){0};

}
void App_Button_FreeRtos(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        App_Button_Task();

        if (App_ButtonLock_IsPressed())
        {
            App_DoorLock_Open();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
void App_Button_Task(void)
{
    uint32_t now = App_Clock_Millis();
    bool pressed1 = BSP_Button_IsPressed();
    bool pressed2 = BSP_Button2_IsPressed();
    bool pressedlock = BSP_ButtonLock_IsPressed();

    buttonlock.event = false;
    button1.event = false;
    button2.event = false;

    if (pressed1 != button1.raw)
    {
        button1.raw = pressed1;
        button1.changed = now;
    }

    if ((uint32_t)(now - button1.changed) >= BUTTON_DEBOUNCE_MS)
    {
        if (button1.stable != button1.raw)
        {
            button1.stable = button1.raw;
            button1.event = button1.stable;
        }
    }

    if (pressed2 != button2.raw)
    {
        button2.raw = pressed2;
        button2.changed = now;
    }

    if ((uint32_t)(now - button2.changed) >= BUTTON_DEBOUNCE_MS)
    {
        if (button2.stable != button2.raw)
        {
            button2.stable = button2.raw;
            button2.event = button2.stable;
        }
    }
    if (pressedlock != buttonlock.raw)
    {
        buttonlock.raw = pressedlock;
        buttonlock.changed = now;
    }

    if ((uint32_t)(now - buttonlock.changed) >= BUTTON_DEBOUNCE_MS)
    {
        if (buttonlock.stable != buttonlock.raw)
        {
            buttonlock.stable = buttonlock.raw;
            buttonlock.event = buttonlock.stable;
        }
    }
}

bool App_Button_IsPressed(void)
{
    bool pressed = button1.event;
    button1.event = false;
    return pressed;
}

bool App_Button2_IsPressed(void)
{
    bool pressed = button2.event;
    button2.event = false;
    return pressed;
}

bool App_ButtonLock_IsPressed(void)
{
    bool pressed = buttonlock.event;
    buttonlock.event = false;
    return pressed;
}
