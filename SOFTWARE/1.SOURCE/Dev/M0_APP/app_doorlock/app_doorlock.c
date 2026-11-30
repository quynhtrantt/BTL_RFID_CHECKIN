#include "app_doorlock.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define DOOR_OPEN_TIME_MS 5000U

typedef enum
{
    DOOR_CLOSED,
    DOOR_OPEN
} DoorState_t;

static QueueHandle_t door_queue;
static DoorLock_SetLED_t led_set;


bool App_DoorLock_Init(DoorLock_SetLED_t set_led)
{
    if (set_led == NULL || door_queue != NULL)
    {
        return false;
    }

    set_led(false);

    door_queue = xQueueCreate(1, sizeof(TickType_t));

    if (door_queue == NULL)
    {
        return false;
    }

    led_set = set_led;

    return true;
}


bool App_DoorLock_Open(void)
{
    if (door_queue == NULL)
    {
        return false;
    }

    TickType_t time = xTaskGetTickCount();

    return xQueueOverwrite(door_queue, &time) == pdPASS;
}


void App_DoorLock_FreeRtosTask(void *argument)
{
    (void)argument;

    DoorState_t state = DOOR_CLOSED;

    TickType_t open_time = 0;
    TickType_t card_time;
    TickType_t elapsed;
    TickType_t wait_time;

    const TickType_t duration = pdMS_TO_TICKS(DOOR_OPEN_TIME_MS);

    for (;;)
    {
        switch (state)
        {
        case DOOR_CLOSED:

            wait_time = portMAX_DELAY;

            break;

        case DOOR_OPEN:

            elapsed = xTaskGetTickCount() - open_time;

            if (elapsed < duration)
            {
                wait_time = duration - elapsed;
            }
            else
            {
                wait_time = 0;
            }

            break;

        default:

            led_set(false);

            state = DOOR_CLOSED;

            continue;
        }

        if (xQueueReceive(door_queue, &card_time, wait_time) == pdPASS)
        {
            open_time = card_time;

            elapsed = xTaskGetTickCount() - open_time;

            if (elapsed < duration)
            {
                if (state == DOOR_CLOSED)
                {
                    led_set(true);

                    state = DOOR_OPEN;
                }
            }
            else
            {
                led_set(false);

                state = DOOR_CLOSED;
            }
        }
        else if (state == DOOR_OPEN)
        {
            led_set(false);

            state = DOOR_CLOSED;
        }
    }
}

