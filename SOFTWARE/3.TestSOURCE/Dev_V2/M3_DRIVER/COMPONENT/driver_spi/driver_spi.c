#include "driver_spi.h"
#include "stm32f1xx_hal.h"
#include <stddef.h>

static SPI_HandleTypeDef *spi_handle;

void Driver_SPI_Assign(void *handle) {
    spi_handle = (SPI_HandleTypeDef *)handle;
}

bool Driver_SPI_Transfer(uint8_t data, uint8_t *received) {
    if (spi_handle == NULL || received == NULL)
        return false;
    return HAL_SPI_TransmitReceive(spi_handle, &data, received, 1, 5) == HAL_OK;
}
