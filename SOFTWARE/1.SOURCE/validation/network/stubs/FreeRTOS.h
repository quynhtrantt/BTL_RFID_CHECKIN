#ifndef NETWORK_TEST_FREERTOS_H
#define NETWORK_TEST_FREERTOS_H
#include <stdint.h>
#define __get_PRIMASK() 0U
#define __disable_irq() ((void)0)
#define __set_PRIMASK(mask) ((void)(mask))
#define pdMS_TO_TICKS(ms) (ms)
#endif
