#include "App_Airbag.h"
#include "Rte.h"
#include "../../common/mcal/Gpt.h"
#include "../../common/mcal/Pwm.h"
#include <math.h>
#include <stdio.h>

static uint8_t is_crashed = 0;
static uint32_t crash_time = 0;
static uint8_t is_logged = 0;
static uint32_t last_emergency_tx = 0;
static uint32_t last_safe_tx = 0;

void App_Airbag_Init(void)
{
    Pwm_Init(PWM_CH_AIRBAG_BUZZER);
    Pwm_SetDutyCycle(PWM_CH_AIRBAG_BUZZER, 65535); // Denied buzzer 
    
    // Broadcast status 
    Rte_Write_AirbagStatus(0);
}

void App_Airbag_MainFunction(void)
{
    uint32_t now = Gpt_GetTimeElapsed();

    float Ax = 0.0f, Ay = 0.0f, Az = 0.0f;
    if (!Rte_Read_Accel(&Ax, &Ay, &Az)) {
        return;
    }
    
    float accel_vector = sqrtf(Ax*Ax + Ay*Ay + Az*Az);

    if (accel_vector > 1.5f && is_crashed == 0)
    {
      is_crashed = 1;
      crash_time = now;
      is_logged = 0;
    }
    
    if (is_crashed == 1)
    {
      if (now - crash_time > 5000)
      {
        Pwm_SetDutyCycle(PWM_CH_AIRBAG_BUZZER, 65535); // Off buzzer
      }
      else
      {
        Pwm_SetDutyCycle(PWM_CH_AIRBAG_BUZZER, 0); // On buzzer
        if (is_logged == 0) {
          printf("[Airbag] CRASH DETECTED! Accel=%.2fg\r\n", accel_vector);
          is_logged = 1;
        }
      }
      
      if (now - last_emergency_tx >= 100)
      {
        last_emergency_tx = now;
        Rte_Write_AirbagStatus(1);
      }
    }
    else
    {
      if (now - last_safe_tx >= 500)
      {
        last_safe_tx = now;
        Rte_Write_AirbagStatus(0);
      }
    }
}
