#include "Pwm.h"
#include "stm32f1xx_hal.h"

// Extern variables linked from generated CubeMX code
// Using weak attribute to prevent linker errors if a node doesn't define them
#ifdef HAL_TIM_MODULE_ENABLED
__attribute__((weak)) TIM_HandleTypeDef htim2;
__attribute__((weak)) TIM_HandleTypeDef htim3;
#endif

void Pwm_Init(Pwm_ChannelType Channel)
{
    switch(Channel) {
        case PWM_CH_EPS_SERVO:
        case PWM_CH_ABS_R1A:
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
            break;
        case PWM_CH_ABS_R1B:
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
            break;
        case PWM_CH_ABS_L1A:
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
            break;
        case PWM_CH_ABS_L1B:
            HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
            break;
        case PWM_CH_AIRBAG_BUZZER:
            HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
            break;
    }
}

void Pwm_DeInit(Pwm_ChannelType Channel)
{
    switch(Channel) {
        case PWM_CH_EPS_SERVO:
        case PWM_CH_ABS_R1A:
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
            break;
        case PWM_CH_ABS_R1B:
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
            break;
        case PWM_CH_ABS_L1A:
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_3);
            break;
        case PWM_CH_ABS_L1B:
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_4);
            break;
        case PWM_CH_AIRBAG_BUZZER:
            HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
            break;
    }
}

void Pwm_SetDutyCycle(Pwm_ChannelType Channel, uint32_t DutyCycle)
{
    switch(Channel) {
        case PWM_CH_EPS_SERVO:
        case PWM_CH_ABS_R1A:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, DutyCycle);
            break;
        case PWM_CH_ABS_R1B:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, DutyCycle);
            break;
        case PWM_CH_ABS_L1A:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, DutyCycle);
            break;
        case PWM_CH_ABS_L1B:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, DutyCycle);
            break;
        case PWM_CH_AIRBAG_BUZZER:
            __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, DutyCycle);
            break;
    }
}
