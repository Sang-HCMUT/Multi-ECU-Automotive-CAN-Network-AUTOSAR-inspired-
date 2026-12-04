#include "Dio.h"
#include "stm32f1xx_hal.h"

Dio_LevelType Dio_ReadChannel(Dio_ChannelType channel)
{
#ifdef HAL_GPIO_MODULE_ENABLED
    switch (channel) {
        case DIO_CH_BRAKE_BTN:
            return (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_SET) ? DIO_HIGH : DIO_LOW;
        default:
            break;
    }
#else
    (void)channel;
#endif
    return DIO_HIGH;
}
