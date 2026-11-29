#include "bsp_led.h"
#include "board.h"
#include "driver_gpio.h"


void BSP_LED_Lock_Set(bool state)
{
    Driver_GPIO_Write(LED_LOCK_PORT, LED_LOCK_PIN, state);
}
