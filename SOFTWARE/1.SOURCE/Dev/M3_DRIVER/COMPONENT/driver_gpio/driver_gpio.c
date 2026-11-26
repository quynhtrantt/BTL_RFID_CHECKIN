#include "driver_gpio.h"
#include "stm32f1xx_hal.h"

static Driver_GPIO_InterruptFn interrupt_callbacks[16];

static bool enable_clock(void *port) {
    if (port == GPIOA)
    {
        __HAL_RCC_GPIOA_CLK_ENABLE();
    }
    else if (port == GPIOB)
    {
        __HAL_RCC_GPIOB_CLK_ENABLE();
    }
    else if (port == GPIOC)
    {
        __HAL_RCC_GPIOC_CLK_ENABLE();
    }
    else
    {
        return false;
    }

    return true;
}

void Driver_GPIO_InitInputPullUp(void *port, uint16_t pin) {
    if (!enable_clock(port))
        return;

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init((GPIO_TypeDef *)port, &gpio);
}

void Driver_GPIO_InitOutput(void *port, uint16_t pin, bool initial_state) {
    if (!enable_clock(port))
        return;

    Driver_GPIO_Write(port, pin, initial_state);
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init((GPIO_TypeDef *)port, &gpio);
}

void Driver_GPIO_InitInterruptFalling(void *port, uint16_t pin, Driver_GPIO_InterruptFn callback) {
    if (!pin || (pin & (pin - 1U)) || !callback || !enable_clock(port))
        return;

    unsigned line = 0;
    while ((pin >> line) != 1U)
        line++;
    interrupt_callbacks[line] = callback;

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = pin;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init((GPIO_TypeDef *)port, &gpio);

    IRQn_Type irq;
    if (line <= 4U)
        irq = (IRQn_Type)(EXTI0_IRQn + line);
    else
        irq = line <= 9U ? EXTI9_5_IRQn : EXTI15_10_IRQn;
    HAL_NVIC_SetPriority(irq, 5, 0);
    HAL_NVIC_EnableIRQ(irq);
}

void Driver_GPIO_Write(void *port, uint16_t pin, bool state) {
    HAL_GPIO_WritePin((GPIO_TypeDef *)port, pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool Driver_GPIO_Read(void *port, uint16_t pin) {
    return (HAL_GPIO_ReadPin((GPIO_TypeDef *)port, pin) == GPIO_PIN_SET);
}

void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    for (unsigned line = 0; line < 16U; line++)
    {
        if ((pin & (1U << line)) && interrupt_callbacks[line])
            interrupt_callbacks[line]();
    }
}
