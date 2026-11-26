#ifndef M3_DRIVER_COMPONENT_DRIVER_SPI_DRIVER_SPI_H_
#define M3_DRIVER_COMPONENT_DRIVER_SPI_DRIVER_SPI_H_

#include <stdint.h>
#include <stdbool.h>

void Driver_SPI_Assign(void *handle);
bool Driver_SPI_Transfer(uint8_t data, uint8_t *received);

#endif
