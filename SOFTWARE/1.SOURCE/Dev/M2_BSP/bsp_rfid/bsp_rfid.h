#ifndef BSP_RFID_H
#define BSP_RFID_H

#include <stdbool.h>
#include <stdint.h>

#define RFID_UID_MAX_SIZE 10U

typedef struct
{
    uint8_t uid[RFID_UID_MAX_SIZE];
    uint8_t size;
} RFID_UID_t;

typedef enum
{
    BSP_RFID_WAITING,
    BSP_RFID_OK,
    BSP_RFID_NO_CARD,
    BSP_RFID_ERROR
} BSP_RFID_Status_t;

void BSP_RFID_Init(void);
bool BSP_RFID_Ready(void);
const char *BSP_RFID_ErrorText(void);
BSP_RFID_Status_t BSP_RFID_ReadUID(RFID_UID_t *card);

#endif
