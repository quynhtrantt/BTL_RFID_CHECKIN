#include "bsp_rfid.h"
#include "board.h"
#include "driver_gpio.h"
#include "driver_spi.h"
#include "driver_rfid.h"
#include <string.h>

static void cs_write(bool high)
{
    Driver_GPIO_Write(RFID_CS_PORT, RFID_CS_PIN, high);
}

static void rst_write(bool high)
{
    Driver_GPIO_Write(RFID_RST_PORT, RFID_RST_PIN, high);
}

void BSP_RFID_Init(void)
{
    Driver_GPIO_InitOutput(RFID_CS_PORT, RFID_CS_PIN, true);
    Driver_GPIO_InitOutput(RFID_RST_PORT, RFID_RST_PIN, true);
   // Driver_GPIO_InitInterruptFalling(RFID_IRQ_PORT, RFID_IRQ_PIN, Driver_RFID_IRQ);

    Driver_SPI_Assign(&hspi1);
    const Driver_RFID_IO_t io = {
        .spi = Driver_SPI_Transfer,
        .cs = cs_write,
        .rst = rst_write,
        .tick = HAL_GetTick,
        .delay = HAL_Delay
    };
    Driver_RFID_Init(&io);
}

bool BSP_RFID_Ready(void)
{
    return Driver_RFID_Ready();
}

const char *BSP_RFID_ErrorText(void)
{
    return Driver_RFID_ErrorText();
}

BSP_RFID_Status_t BSP_RFID_ReadUID(RFID_UID_t *card)
{
    if (!card)
    {
        return BSP_RFID_ERROR;
    }

    Driver_RFID_UID_t uid;
    Driver_RFID_Status_t status = Driver_RFID_ReadUID(&uid);
    switch (status)
    {
    case DRIVER_RFID_WAITING:
        return BSP_RFID_WAITING;
    case DRIVER_RFID_NO_CARD:
        return BSP_RFID_NO_CARD;
    case DRIVER_RFID_OK:
        if (uid.size == 0 || uid.size > sizeof(card->uid))
        {
            return BSP_RFID_ERROR;
        }
        memset(card, 0, sizeof(*card));
        memcpy(card->uid, uid.uid, uid.size);
        card->size = uid.size;
        return BSP_RFID_OK;
    default:
        return BSP_RFID_ERROR;
    }
}
