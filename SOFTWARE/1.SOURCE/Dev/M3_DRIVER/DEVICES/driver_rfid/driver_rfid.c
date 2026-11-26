#include "driver_rfid.h"
#include <stddef.h>
#include <string.h>

static Driver_RFID_IO_t io;
static bool ready;
static volatile bool irq_pending;
static uint32_t started;
static uint32_t last_poll;
static const uint8_t levels[] = {0x93, 0x95, 0x97};
typedef enum
{
    READ_IDLE,
    READ_REQUEST,
    READ_UID,
    READ_SELECT,
    READ_HALT
} ReadStep_t;

static ReadStep_t step;
static Driver_RFID_UID_t uid;
static uint8_t level;
static uint8_t block[5];
static uint32_t last_read;

static const char *error_text = "Chua khoi tao";

static uint32_t get_tick(void)
{
    return io.tick();
}

static bool register_valid(uint8_t reg)
{
    if (!io.cs || !io.spi)
    {
        error_text = "Chua gan CS";
        return false;
    }
    if (reg > 0x3FU)
    {
        error_text = "Thanh ghi loi";
        return false;
    }
    return true;
}

bool Driver_RFID_WriteReg(uint8_t reg, uint8_t value)
{
    if (!register_valid(reg))
    {
        return false;
    }
    uint8_t received;
    io.cs(false);
    bool ok =
        io.spi((reg << 1) & 0x7EU, &received) && io.spi(value, &received);
    io.cs(true);
    if (!ok)
    {
        ready = false;
        error_text = "SPI truyen loi";
    }
    return ok;
}

bool Driver_RFID_ReadReg(uint8_t reg, uint8_t *value)
{
    if (!value || !register_valid(reg))
    {
        return false;
    }
    uint8_t received;
    io.cs(false);
    bool ok = io.spi(((reg << 1) & 0x7EU) | 0x80U, &received) &&
              io.spi(0, value);
    io.cs(true);
    if (!ok)
    {
        ready = false;
        error_text = "SPI truyen loi";
    }
    return ok;
}

bool Driver_RFID_Init(const Driver_RFID_IO_t *config)
{
    ready = false;
    irq_pending = false;
    memset(&io, 0, sizeof(io));
    error_text = "Chua gan giao tiep";
    if (!config || !config->spi || !config->cs || !config->rst || !config->tick || !config->delay)
    {
        return false;
    }
    io = *config;
    step = READ_IDLE;
    last_read = get_tick() - 80U;
    if (!io.cs || !io.spi)
    {
        return false;
    }
    io.cs(true);
    if (io.rst)
    {
        io.rst(false);
        io.delay(10);
        io.rst(true);
        io.delay(50);
    }
    if (!Driver_RFID_WriteReg(RFID_REG_COMMAND, 0x0F))
    {
        return false;
    }
    io.delay(50);
    uint32_t started = get_tick();
    uint8_t value;
    for (;;)
    {
        if (!Driver_RFID_ReadReg(RFID_REG_COMMAND, &value))
        {
            return false;
        }
        if (!(value & 0x10U))
        {
            break;
        }
        if ((uint32_t)(get_tick() - started) >= 50U)
        {
            error_text = "Reset RC522 loi";
            return false;
        }
        io.delay(1);
    }
    if (!Driver_RFID_ReadReg(RFID_REG_VERSION, &value))
    {
        return false;
    }
    if (value == 0 || value == 0xFF)
    {
        error_text = "Kiem tra SPI/day";
        return false;
    }

    static const uint8_t settings[][2] = {
        {RFID_REG_TIMER_MODE, 0x80},
		{RFID_REG_TIMER_PRESCALER, 0xA9},
        {RFID_REG_TIMER_RELOAD_H, 0x03},
		{RFID_REG_TIMER_RELOAD_L, 0xE8},
        {RFID_REG_TX_MODE, 0},
		{RFID_REG_RX_MODE, 0},
        {RFID_REG_MOD_WIDTH, 0x26},
		{RFID_REG_TX_ASK, 0x40},
        {RFID_REG_MODE, 0x3D},
		{RFID_REG_COLLISION, 0x80},
        {RFID_REG_IRQ_ENABLE, 0xA3},
		{0x03, 0}};
    for (unsigned i = 0; i < sizeof(settings) / sizeof(settings[0]); i++)
    {
        if (!Driver_RFID_WriteReg(settings[i][0], settings[i][1]))
        {
            return false;
        }
    }
    if (!Driver_RFID_ReadReg(RFID_REG_TX_CONTROL, &value) ||
        !Driver_RFID_WriteReg(RFID_REG_TX_CONTROL, value | 3U) ||
        !Driver_RFID_WriteReg(RFID_REG_IRQ, 0x7F))
    {
        return false;
    }
    ready = true;
    error_text = "OK";
    return true;
}

bool Driver_RFID_Ready(void)
{
    return ready;
}

const char *Driver_RFID_ErrorText(void)
{
    return error_text;
}

void Driver_RFID_IRQ(void)
{
    irq_pending = true;
}

static void crc_a(const uint8_t *data, unsigned length, uint8_t result[2])
{
    uint16_t crc = 0x6363U;
    while (length--)
    {
        uint8_t value = *data++ ^ (uint8_t)crc;
        value ^= (uint8_t)(value << 4);
        crc = (crc >> 8) ^ ((uint16_t)value << 8) ^ ((uint16_t)value << 3) ^ (value >> 4);
    }
    result[0] = (uint8_t)crc;
    result[1] = (uint8_t)(crc >> 8);
}

static bool send_frame(const uint8_t *data, unsigned length, uint8_t bits)
{
    if (!ready)
    {
        return false;
    }

    if (!Driver_RFID_WriteReg(RFID_REG_COMMAND, 0))
    {
        return false;
    }
    if (!Driver_RFID_WriteReg(RFID_REG_IRQ, 0x7F))
    {
        return false;
    }
    if (!Driver_RFID_WriteReg(RFID_REG_FIFO_LEVEL, 0x80))
    {
        return false;
    }
    if (!Driver_RFID_WriteReg(RFID_REG_FRAMING, bits))
    {
        return false;
    }

    irq_pending = false;
    for (unsigned i = 0; i < length; i++)
    {
        if (!Driver_RFID_WriteReg(RFID_REG_FIFO, data[i]))
        {
            return false;
        }
    }

    if (!Driver_RFID_WriteReg(RFID_REG_COMMAND, 0x0C))
    {
        return false;
    }
    if (!Driver_RFID_WriteReg(RFID_REG_FRAMING, 0x80U | bits))
    {
        return false;
    }

    started = get_tick();
    last_poll = started;
    error_text = "OK";
    return true;
}

static Driver_RFID_Status_t receive_frame(uint8_t *data, unsigned capacity, unsigned *length)
{
    if (!Driver_RFID_Ready())
    {
        return DRIVER_RFID_ERROR;
    }
    uint32_t now = get_tick();
    if (!irq_pending && (uint32_t)(now - last_poll) < 1U)
    {
        return DRIVER_RFID_WAITING;
    }
    irq_pending = false;
    last_poll = now;
    uint8_t irq, error, count, control;
    if (!Driver_RFID_ReadReg(RFID_REG_IRQ, &irq))
    {
        return DRIVER_RFID_ERROR;
    }
    if (irq & 0x22U)
    {
        if (!Driver_RFID_ReadReg(RFID_REG_ERROR, &error) || (error & 0x1BU) || !(irq & 0x20U) ||
            !Driver_RFID_ReadReg(RFID_REG_FIFO_LEVEL, &count) ||
            !Driver_RFID_ReadReg(RFID_REG_CONTROL, &control))
        {
            error_text = "Khung the loi";
            return DRIVER_RFID_ERROR;
        }
        count &= 0x7FU;
        if (count > capacity || (control & 7U))
        {
            error_text = "Do dai khung loi";
            return DRIVER_RFID_ERROR;
        }
        for (unsigned i = 0; i < count; i++)
        {
            if (!Driver_RFID_ReadReg(RFID_REG_FIFO, data + i))
            {
                return DRIVER_RFID_ERROR;
            }
        }
        *length = count;
        return DRIVER_RFID_OK;
    }
    if ((irq & 1U) || (uint32_t)(now - started) >= 35U)
    {
        return DRIVER_RFID_NO_CARD;
    }
    return DRIVER_RFID_WAITING;
}

static void stop_reading(void)
{
    if (Driver_RFID_Ready())
    {
        Driver_RFID_WriteReg(RFID_REG_COMMAND, 0);
        Driver_RFID_WriteReg(RFID_REG_FRAMING, 0);
        Driver_RFID_WriteReg(RFID_REG_IRQ, 0x7F);
    }
    irq_pending = false;
}

static bool request_card(void)
{
    const uint8_t command = 0x52;
    return send_frame(&command, 1, 7);
}

static Driver_RFID_Status_t read_request(void)
{
    uint8_t response[2];
    unsigned length = 0;
    Driver_RFID_Status_t status = receive_frame(response, sizeof(response), &length);
    if (status == DRIVER_RFID_OK && length != 2)
    {
        error_text = "ATQA loi";
        return DRIVER_RFID_ERROR;
    }
    return status;
}

static bool request_uid(uint8_t level)
{
    if (level >= sizeof(levels))
    {
        return false;
    }
    uint8_t command[] = {levels[level], 0x20};
    return send_frame(command, sizeof(command), 0);
}

static Driver_RFID_Status_t read_uid(uint8_t block[5])
{
    if (!block)
    {
        return DRIVER_RFID_ERROR;
    }
    unsigned length = 0;
    Driver_RFID_Status_t status = receive_frame(block, 5, &length);
    if (status == DRIVER_RFID_OK &&
        (length != 5 || (block[0] ^ block[1] ^ block[2] ^ block[3]) != block[4]))
    {
        error_text = "UID BCC loi";
        return DRIVER_RFID_ERROR;
    }
    return status;
}

static bool select_card(uint8_t level, const uint8_t block[5])
{
    if (level >= sizeof(levels) || !block)
    {
        return false;
    }
    uint8_t command[9] = {levels[level], 0x70};
    memcpy(command + 2, block, 5);
    crc_a(command, 7, command + 7);
    return send_frame(command, sizeof(command), 0);
}

static Driver_RFID_Status_t read_selection(const uint8_t block[5], Driver_RFID_UID_t *uid, bool *more)
{
    if (!block || !uid || !more)
    {
        return DRIVER_RFID_ERROR;
    }
    uint8_t response[3] = {0}, crc[2];
    unsigned length = 0;
    Driver_RFID_Status_t status = receive_frame(response, sizeof(response), &length);
    if (status != DRIVER_RFID_OK)
    {
        return status;
    }
    crc_a(response, 1, crc);
    *more = (response[0] & 4U) != 0;
    bool tag = block[0] == 0x88;
    unsigned count = tag ? 3U : 4U;
    if (length != 3 || response[1] != crc[0] || response[2] != crc[1] || *more != tag ||
        uid->size + count > DRIVER_RFID_UID_MAX_SIZE)
    {
        error_text = "SAK CRC loi";
        return DRIVER_RFID_ERROR;
    }
    memcpy(uid->uid + uid->size, block + (tag ? 1 : 0), count);
    uid->size += count;
    return DRIVER_RFID_OK;
}

static bool halt_card(void)
{
    uint8_t command[] = {0x50, 0, 0, 0};
    crc_a(command, 2, command + 2);
    return send_frame(command, sizeof(command), 0);
}

static Driver_RFID_Status_t finish_halt(void)
{
    uint8_t response[1];
    unsigned length = 0;
    Driver_RFID_Status_t status = receive_frame(response, sizeof(response), &length);
    if (status != DRIVER_RFID_WAITING)
    {
        stop_reading();
    }
    if (status == DRIVER_RFID_NO_CARD)
    {
        return DRIVER_RFID_OK;
    }
    return status;
}

Driver_RFID_Status_t Driver_RFID_ReadUID(Driver_RFID_UID_t *card)
{
    if (!ready || !card)
    {
        return DRIVER_RFID_ERROR;
    }

    Driver_RFID_Status_t status;
    bool more = false;

    switch (step)
    {
    case READ_IDLE:
        if ((uint32_t)(get_tick() - last_read) < 80U)
        {
            return DRIVER_RFID_WAITING;
        }
        last_read = get_tick();
        memset(&uid, 0, sizeof(uid));
        level = 0;
        if (request_card())
        {
            step = READ_REQUEST;
            return DRIVER_RFID_WAITING;
        }
        break;

    case READ_REQUEST:
        status = read_request();
        if (status == DRIVER_RFID_WAITING)
        {
            return status;
        }
        if (status == DRIVER_RFID_NO_CARD)
        {
            stop_reading();
            step = READ_IDLE;
            return status;
        }
        if (status == DRIVER_RFID_OK && request_uid(level))
        {
            step = READ_UID;
            return DRIVER_RFID_WAITING;
        }
        break;

    case READ_UID:
        status = read_uid(block);
        if (status == DRIVER_RFID_WAITING)
        {
            return status;
        }
        if (status == DRIVER_RFID_OK && select_card(level, block))
        {
            step = READ_SELECT;
            return DRIVER_RFID_WAITING;
        }
        break;

    case READ_SELECT:
        status = read_selection(block, &uid, &more);
        if (status == DRIVER_RFID_WAITING)
        {
            return status;
        }
        if (status != DRIVER_RFID_OK)
        {
            break;
        }
        if (more)
        {
            if (level >= 2U)
            {
                error_text = "UID qua dai";
                break;
            }
            level++;
            if (request_uid(level))
            {
                step = READ_UID;
                return DRIVER_RFID_WAITING;
            }
            break;
        }
        if (halt_card())
        {
            *card = uid;
            step = READ_HALT;
            return DRIVER_RFID_OK;
        }
        break;

    case READ_HALT:
        status = finish_halt();
        if (status != DRIVER_RFID_WAITING)
        {
            step = READ_IDLE;
        }
        if (status == DRIVER_RFID_ERROR)
        {
            return status;
        }
        return DRIVER_RFID_WAITING;
    }

    stop_reading();
    step = READ_IDLE;
    return DRIVER_RFID_ERROR;
}
