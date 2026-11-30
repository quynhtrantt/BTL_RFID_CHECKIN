#ifndef APP_RFID_H
#define APP_RFID_H

#include "bsp_rfid.h"

void App_RFID_Init(void);
void App_RFID_Task(void);
bool App_RFID_Ready(void);
const char *App_RFID_ErrorText(void);
void App_RFID_Start(bool read_again);
void App_RFID_Stop(void);
bool App_RFID_HasNewCard(void);
const RFID_UID_t *App_RFID_GetCard(void);

void App_RFID_FreeRtos(void *pvParameters);

#endif
