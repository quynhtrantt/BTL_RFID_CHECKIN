#ifndef M3_DRIVER_DEVICES_DRIVER_RFID_DRIVER_RFID_H_
#define M3_DRIVER_DEVICES_DRIVER_RFID_DRIVER_RFID_H_

#include <stdint.h>
#include <stdbool.h>

#define DRIVER_RFID_UID_MAX_SIZE 10U

typedef struct
{
    uint8_t uid[DRIVER_RFID_UID_MAX_SIZE];
    uint8_t size;
} Driver_RFID_UID_t;

typedef enum
{
    DRIVER_RFID_WAITING,
    DRIVER_RFID_OK,
    DRIVER_RFID_NO_CARD,
    DRIVER_RFID_ERROR
} Driver_RFID_Status_t;

typedef enum
{
    RFID_REG_COMMAND = 0x01,
    RFID_REG_IRQ_ENABLE = 0x02,
    RFID_REG_IRQ = 0x04,
    RFID_REG_ERROR = 0x06,
    RFID_REG_FIFO = 0x09,
    RFID_REG_FIFO_LEVEL = 0x0A,
    RFID_REG_CONTROL = 0x0C,
    RFID_REG_FRAMING = 0x0D,
    RFID_REG_COLLISION = 0x0E,
    RFID_REG_MODE = 0x11,
    RFID_REG_TX_MODE = 0x12,
    RFID_REG_RX_MODE = 0x13,
    RFID_REG_TX_CONTROL = 0x14,
    RFID_REG_TX_ASK = 0x15,
    RFID_REG_MOD_WIDTH = 0x24,
    RFID_REG_TIMER_MODE = 0x2A,
    RFID_REG_TIMER_PRESCALER = 0x2B,
    RFID_REG_TIMER_RELOAD_H = 0x2C,
    RFID_REG_TIMER_RELOAD_L = 0x2D,
    RFID_REG_VERSION = 0x37
} RFID_Register_t;

typedef struct
{
    bool (*spi)(uint8_t data, uint8_t *received);
    void (*cs)(bool high);
    void (*rst)(bool high);
    uint32_t (*tick)(void);
    void (*delay)(uint32_t ms);
} Driver_RFID_IO_t;

bool Driver_RFID_Init(const Driver_RFID_IO_t *config);
bool Driver_RFID_Ready(void);
const char *Driver_RFID_ErrorText(void);
void Driver_RFID_IRQ(void);
Driver_RFID_Status_t Driver_RFID_ReadUID(Driver_RFID_UID_t *card);
bool Driver_RFID_WriteReg(uint8_t reg, uint8_t value);
bool Driver_RFID_ReadReg(uint8_t reg, uint8_t *value);

#endif
