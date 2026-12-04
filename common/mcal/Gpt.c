#include "Gpt.h"
#include "stm32f1xx_hal.h"

uint32_t Gpt_GetTimeElapsed(void)
{
    return HAL_GetTick();
}

void Gpt_Delay(uint32_t ms)
{
    HAL_Delay(ms);
}
