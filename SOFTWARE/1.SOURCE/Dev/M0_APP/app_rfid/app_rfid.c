#include "app_rfid.h"

#include <string.h>
#include "FreeRTOS.h"
#include "task.h"


static RFID_UID_t card;
static RFID_UID_t previous;
static bool enabled;
static bool present;
static bool new_card;
static uint8_t misses;

void App_RFID_Init(void)
{
    BSP_RFID_Init();
    memset(&card, 0, sizeof(card));
    memset(&previous, 0, sizeof(previous));
    enabled = true;
    present = false;
    new_card = false;
    misses = 0;
}

bool App_RFID_Ready(void)
{
    return BSP_RFID_Ready();
}

const char *App_RFID_ErrorText(void)
{
    return BSP_RFID_ErrorText();
}

void App_RFID_Start(bool read_again)
{
    enabled = true;
    new_card = false;
    card.size = 0;
    misses = 0;
    if (read_again)
    {
        present = false;
    }
}

void App_RFID_Stop(void)
{
    enabled = false;
    new_card = false;
}


void App_RFID_FreeRtos(void *pvParameters)
{
	  (void)pvParameters;

	    for (;;)
	    {
	        App_RFID_Task();

	        vTaskDelay(10);
	    }
}

void App_RFID_Task(void)
{
    RFID_UID_t uid;
    BSP_RFID_Status_t status = BSP_RFID_ReadUID(&uid);

    if (status == BSP_RFID_WAITING)
    {
        return;
    }
    if (status == BSP_RFID_ERROR)
    {
        if (!BSP_RFID_Ready())
        {
            present = false;
            new_card = false;
            misses = 0;
        }
        return;
    }
    if (status == BSP_RFID_NO_CARD)
    {
        if (misses < 3U)
        {
            misses++;
        }
        if (misses >= 3U)
        {
            present = false;
        }
        return;
    }

    bool changed = !present || previous.size != uid.size;
    if (!changed)
    {
        changed = memcmp(previous.uid, uid.uid, uid.size) != 0;
    }
    previous = uid;
    present = true;
    misses = 0;

    if (enabled && changed)
    {
        card = uid;
        new_card = true;
    }
}

bool App_RFID_HasNewCard(void)
{
    bool event = new_card;
    new_card = false;
    return event;
}

const RFID_UID_t *App_RFID_GetCard(void)
{
    if (card.size == 0)
    {
        return NULL;
    }
    return &card;
}
