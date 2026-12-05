#ifndef MOCK_STM32F1XX_HAL_H
#define MOCK_STM32F1XX_HAL_H

#include <stdint.h>

#define GPIO_PIN_4 ((uint16_t)0x0010U)
#define GPIO_PIN_5 ((uint16_t)0x0020U)

static inline void __disable_irq(void) {}
static inline void __enable_irq(void) {}
static inline void NVIC_SystemReset(void) {}

#endif /* MOCK_STM32F1XX_HAL_H */
