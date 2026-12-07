#include "driver_esp.h"
#include "fifo.h"
#include "esp_trace.h"
#include "stm32f1xx_hal.h"
#include <string.h>

static UART_HandleTypeDef *esp_uart;
static FIFO_t rx_fifo;
static uint8_t rx_storage[512], tx_storage[640], rx_byte;
static volatile bool rx_armed, rx_fault, tx_busy;
static bool trace_waiting;
static volatile uint32_t rx_count, error_bits;

static void receive_byte(void)
{
    rx_armed = HAL_UART_Receive_IT(esp_uart, &rx_byte, 1U) == HAL_OK;
}

bool Driver_ESP_Init(void *uart)
{
    if (uart == NULL || esp_uart != NULL)
    {
        return false;
    }
    esp_uart = uart;
    if (!FIFO_Init(&rx_fifo, rx_storage, sizeof(rx_storage)))
    {
        esp_uart = NULL;
        return false;
    }
    rx_fault = false;
    tx_busy = false;
    rx_count = error_bits = 0U;
    trace_waiting = false;
    EspTrace_Init();
    receive_byte();
    return rx_armed;
}

void Driver_ESP_Task(void)
{
    if (esp_uart != NULL && !rx_armed)
    {
        uint32_t mask = __get_PRIMASK();
        __disable_irq();
        receive_byte();
        __set_PRIMASK(mask);
    }
}

bool Driver_ESP_Send(const uint8_t *data, uint16_t length)
{
    if (esp_uart == NULL || data == NULL || length == 0U ||
        length > sizeof(tx_storage) || tx_busy)
    {
        return false;
    }
    if (!EspTrace_CanWriteTx(length))
    {
        trace_waiting = true;
        return false;
    }
    trace_waiting = false;
    /* Record the TX attempt before enabling TX IRQ so fast replies cannot precede it. */
    if (!EspTrace_WriteTx(data, length))
    {
        trace_waiting = true;
        return false;
    }
    memcpy(tx_storage, data, length);
    tx_busy = true;
    if (HAL_UART_Transmit_IT(esp_uart, tx_storage, length) != HAL_OK)
    {
        tx_busy = false;
        return false;
    }
    return true;
}

bool Driver_ESP_Busy(void)
{
    return tx_busy || trace_waiting;
}

uint32_t Driver_ESP_RxCount(void) { return rx_count; }
uint32_t Driver_ESP_ErrorBits(void) { return error_bits; }
void Driver_ESP_ClearDiagnostics(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    rx_count = error_bits = 0U;
    __set_PRIMASK(mask);
}

int Driver_ESP_ReadByte(uint8_t *value)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    int result;
    if (rx_fault)
    {
        rx_fault = false;
        FIFO_Clear(&rx_fifo);
        result = -1;
    }
    else
    {
        result = FIFO_Pop(&rx_fifo, value) ? 1 : 0;
    }
    __set_PRIMASK(mask);
    return result;
}

void Driver_ESP_ResetIO(void)
{
    if (esp_uart != NULL)
    {
        HAL_UART_AbortTransmit(esp_uart);
        tx_busy = false;
        trace_waiting = false;
        FIFO_Clear(&rx_fifo);
    }
}

void Driver_ESP_RxComplete(void *uart)
{
    if (uart != esp_uart || esp_uart == NULL)
    {
        return;
    }
    rx_armed = false;
    rx_count++;
    EspTrace_WriteRx(rx_byte);
    if (!FIFO_Push(&rx_fifo, rx_byte))
    {
        rx_fault = true;
        error_bits |= 0x100U; /* Software RX FIFO overflow, separate from HAL UART bits. */
    }
    receive_byte();
}

void Driver_ESP_TxComplete(void *uart)
{
    if (uart == esp_uart)
    {
        tx_busy = false;
    }
}

void Driver_ESP_Error(void *uart)
{
    if (uart == esp_uart && esp_uart != NULL)
    {
        error_bits |= esp_uart->ErrorCode;
        rx_fault = true;
        HAL_UART_AbortReceive(esp_uart);
        rx_armed = false;
    }
}
