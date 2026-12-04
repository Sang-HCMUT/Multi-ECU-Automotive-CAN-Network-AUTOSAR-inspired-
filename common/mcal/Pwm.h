#ifndef PWM_H
#define PWM_H

#include "../base/Std_Types.h"

// Define PWM Channels based on hardware usage
typedef enum {
    PWM_CH_EPS_SERVO = 0, // EPS TIM3_CH1
    PWM_CH_ABS_L1A,       // ABS TIM3_CH3
    PWM_CH_ABS_L1B,       // ABS TIM3_CH4
    PWM_CH_ABS_R1A,       // ABS TIM3_CH1
    PWM_CH_ABS_R1B,       // ABS TIM3_CH2
    PWM_CH_AIRBAG_BUZZER  // Airbag TIM2_CH1
} Pwm_ChannelType;

void Pwm_Init(Pwm_ChannelType Channel);
void Pwm_SetDutyCycle(Pwm_ChannelType Channel, uint32_t DutyCycle);
void Pwm_DeInit(Pwm_ChannelType Channel);

#endif // PWM_H
