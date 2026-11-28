#ifndef M3_DRIVER_COMPONENT_DRIVER_GPIO_DRIVER_GPIO_H_
#define M3_DRIVER_COMPONENT_DRIVER_GPIO_DRIVER_GPIO_H_

#include <stdint.h>
#include <stdbool.h>

typedef void (*Driver_GPIO_InterruptFn)(void);

void Driver_GPIO_InitInputPullUp(void *port, uint16_t pin);
void Driver_GPIO_InitOutput(void *port, uint16_t pin, bool initial_state);
void Driver_GPIO_InitInterruptFalling(void *port, uint16_t pin, Driver_GPIO_InterruptFn callback);
void Driver_GPIO_Write(void *port, uint16_t pin, bool state);
bool Driver_GPIO_Read(void *port, uint16_t pin);

#endif
