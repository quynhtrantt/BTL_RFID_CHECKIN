#ifndef M0_APP_APP_DOORLOCK_APP_DOORLOCK_H_
#define M0_APP_APP_DOORLOCK_APP_DOORLOCK_H_

#include "bsp_led.h"

#include <stdbool.h>

typedef void (*DoorLock_SetLED_t)(bool state);

bool App_DoorLock_Init(DoorLock_SetLED_t set_led);
bool App_DoorLock_Open(void);
void App_DoorLock_FreeRtosTask(void *argument);

#endif /* M0_APP_APP_DOORLOCK_APP_DOORLOCK_H_ */


