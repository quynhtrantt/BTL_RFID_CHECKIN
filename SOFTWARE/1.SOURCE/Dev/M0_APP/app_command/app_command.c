#include "printf.h"
#include "app_command.h"
#include "app_system.h"
#include "app_clock.h"
#include "app_network.h"
#include "network_trace.h"
#include "bsp_esp.h"
#include "bsp_uart.h"
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

#define COMMAND_SIZE 128U
#define RESPONSE_SPACE 128U
#define RX_BUDGET 64U

typedef enum
{
    REPLY_NONE,
    REPLY_HELP,
    REPLY_USERS,
    REPLY_LOGS,
    REPLY_TIME,
    REPLY_ERROR
} Reply_t;

static Reply_t reply;
static char command[COMMAND_SIZE], error_text[48], rtc_text[20];
static uint16_t command_length;
static bool line_overflow, invalid_character;
static unsigned count, output_index;

static union
{
    AppUser_t users[APP_USER_COUNT];
    AppLog_t logs[APP_LOG_COUNT];
} snapshot;

static void format_uid(const uint8_t *uid_bytes, uint8_t size, char text[21])
{
    static const char hex[] = "0123456789ABCDEF";
    if (!text)
    {
        return;
    }
    text[0] = 0;
    if (!uid_bytes || size > RFID_UID_MAX_SIZE)
    {
        return;
    }
    for (unsigned i = 0; i < size; i++)
    {
        text[i * 2] = hex[uid_bytes[i] >> 4];
        text[i * 2 + 1] = hex[uid_bytes[i] & 15U];
    }
    text[size * 2] = 0;
}

static void reset_line(void)
{
    command_length = 0;
    line_overflow = false;
    invalid_character = false;
}

static void command_error(const char *text)
{
    snprintf(error_text, sizeof(error_text), "ERR %s", text);
    reply = REPLY_ERROR;
}

static void execute_command(void)
{
    command[command_length] = 0;
    char *text = command;
    while (*text == ' ' || *text == '\t')
    {
        text++;
    }
    size_t length = strlen(text);
    while (length && (text[length - 1] == ' ' || text[length - 1] == '\t'))
    {
        text[--length] = 0;
    }
    for (size_t i = 0; i < length; i++)
    {
        if (text[i] >= 'a' && text[i] <= 'z')
        {
            text[i] -= 'a' - 'A';
        }
    }

    count = 0;
    output_index = 0;
    if (!length)
    {
        return;
    }
    if (!strcmp(text, "HELP"))
    {
        reply = REPLY_HELP;
    }
    else if (!strcmp(text, "TIME"))
    {
        uint32_t stamp;
        if (App_Clock_Get(&stamp) && App_Clock_FormatFull(stamp, rtc_text))
        {
            reply = REPLY_TIME;
        }
        else
        {
            command_error("RTC unavailable");
        }
    }
    else if (!strcmp(text, "USERS") || !strcmp(text, "LOGS"))
    {
        if (!App_System_Ready())
        {
            command_error(App_System_ErrorText());
            return;
        }
        if (!strcmp(text, "USERS"))
        {
            for (int i = 0; i < APP_USER_COUNT; i++)
            {
                if (App_System_GetUser(i, &snapshot.users[count]))
                {
                    count++;
                }
            }
            reply = REPLY_USERS;
        }
        else
        {
            for (unsigned i = 0; i < APP_LOG_COUNT; i++)
            {
                if (App_System_ReadLog(i, &snapshot.logs[count]))
                {
                    count++;
                }
            }
            reply = REPLY_LOGS;
        }
    }
    else
    {
        command_error("unknown command; type HELP");
    }
}

static void send_response(void)
{
    if (reply == REPLY_NONE || BSP_UART_TxSpace() < RESPONSE_SPACE)
    {
        return;
    }
    int written = -1;
    bool last = false;
    char uid[21], time[20];
    if (reply == REPLY_HELP)
    {
        static const char *const lines[] = {"HELP BEGIN",
                                            "USERS - registered UID and name",
                                            "LOGS - last 2 successful scans",
                                            "TIME - current RTC",
                                            "HELP - command list",
                                            "HELP END"};
        written = App_Command_Printf("%s\r\n", lines[output_index]);
        last = output_index + 1U == sizeof(lines) / sizeof(lines[0]);
    }
    else if (reply == REPLY_USERS || reply == REPLY_LOGS)
    {
        const char *label = reply == REPLY_USERS ? "USERS" : "LOGS";
        if (!output_index)
        {
            written = App_Command_Printf("%s BEGIN count=%u\r\n", label, count);
        }
        else if (output_index <= count)
        {
            unsigned i = output_index - 1;
            if (reply == REPLY_USERS)
            {
                AppUser_t *user = &snapshot.users[i];
                format_uid(user->card.uid, user->card.size, uid);
                written = App_Command_Printf("%u | %s | %s\r\n", output_index, uid,
                                             user->name[0] ? user->name : "The khong ten");
            }
            else
            {
                AppLog_t *log = &snapshot.logs[i];
                format_uid(log->uid, log->uid_size, uid);
                if (!App_Clock_FormatFull(log->time, time))
                {
                    strcpy(time, "RTC invalid");
                }
                written = App_Command_Printf("%u | %s | %s | %s | seq=%lu\r\n", output_index, uid,
                                             log->name[0] ? log->name : "The khong ten", time,
                                             (unsigned long)log->sequence);
            }
        }
        else
        {
            written = App_Command_Printf("%s END\r\n", label);
            last = true;
        }
    }
    else if (reply == REPLY_TIME)
    {
        written = App_Command_Printf("TIME %s\r\n", rtc_text);
        last = true;
    }
    else if (reply == REPLY_ERROR)
    {
        written = App_Command_Printf("%s\r\n", error_text);
        last = true;
    }
    if (written < 0)
    {
        return;
    }
    output_index++;
    if (last)
    {
        reply = REPLY_NONE;
    }
}

bool App_Command_Init(void)
{
    bool ready = BSP_UART_Init();
    reply = REPLY_NONE;
    reset_line();
    App_Command_Printf("UART READY 115200 8N1\r\nUSERS | LOGS | TIME | HELP\r\n");
    return ready;
}

void App_Command_FreeRtos(void *pvParameters)
{
	  (void)pvParameters;

	    for (;;)
	    {
	        App_Command_Task();

	        vTaskDelay(pdMS_TO_TICKS(1U));
	    }
}

static void send_esp_trace(unsigned budget)
{
    for (unsigned i = 0; i < budget; i++)
    {
        char text[144];
        if (BSP_UART_TxSpace() < sizeof(text)) return;
        uint32_t lost_tx, lost_rx;
        size_t length;
        if (BSP_ESP_TraceLost(&lost_tx, &lost_rx))
        {
            int n = snprintf(text, sizeof(text), "[ESP TRACE LOST] TX=%lu RX=%lu\r\n",
                             (unsigned long)lost_tx, (unsigned long)lost_rx);
            if (n < 0 || (unsigned)n >= sizeof(text)) return;
            length = (size_t)n;
        }
        else
        {
            EspTraceChunk_t chunk;
            if (!BSP_ESP_TracePop(&chunk)) return;
            length = NetworkTrace_Format(chunk.direction, chunk.data, chunk.length, text, sizeof(text));
        }
        if (length != 0U) BSP_UART_Transmit((const uint8_t *)text, (uint16_t)length);
    }
}

void App_Command_Task(void)
{
    BSP_UART_Task();
    if (reply != REPLY_NONE)
    {
        send_response();
        send_esp_trace(2U);
        return;
    }
    for (unsigned i = 0; i < RX_BUDGET; i++)
    {
        uint8_t value;
        int status = BSP_UART_ReadByte(&value);
        if (!status)
        {
            break;
        }
        if (status < 0)
        {
            reset_line();
            command_error("UART RX lost data; resend command");
            break;
        }
        if (value == '\r' || value == '\n')
        {
            if (line_overflow)
            {
                command_error("line too long");
            }
            else if (invalid_character)
            {
                command_error("invalid character");
            }
            else
            {
                execute_command();
            }
            reset_line();
            if (reply != REPLY_NONE)
            {
                break;
            }
        }
        else if (line_overflow || invalid_character)
        {
            continue;
        }
        else if (value == '\b' || value == 0x7F)
        {
            if (command_length)
            {
                command_length--;
            }
        }
        else if ((value < 0x20 && value != '\t') || value > 0x7E)
        {
            invalid_character = true;
        }
        else if (command_length + 1U < sizeof(command))
        {
            command[command_length++] = (char)value;
        }
        else
        {
            line_overflow = true;
        }
    }
    send_response();
    send_esp_trace(4U);
    if (reply == REPLY_NONE && BSP_UART_TxSpace() >= 80U)
    {
        char log[64];
        if (App_Network_PopLog(log, sizeof(log)))
        {
            App_Command_Printf("%s\r\n", log);
        }
    }
}

int App_Command_Printf(const char *format, ...)
{
    if (format == NULL)
    {
        return -1;
    }

    char buffer[128];
    va_list arguments;
    va_start(arguments, format);
    int length = vsnprintf_(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);

    if (length < 0 || (size_t)length >= sizeof(buffer))
    {
        return -1;
    }

    if (!BSP_UART_Transmit((const uint8_t *)buffer, (uint16_t)length))
    {
        return -1;
    }

    return length;
}

void _putchar(char character)
{
    uint8_t value = (uint8_t)character;
    BSP_UART_Transmit(&value, 1U);
}

int __io_putchar(int character)
{
    uint8_t value = (uint8_t)character;
    return BSP_UART_Transmit(&value, 1U) ? value : -1;
}
