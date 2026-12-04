#include "Adc.h"
#include "stm32f1xx_hal.h"

#ifdef HAL_ADC_MODULE_ENABLED

__attribute__((weak)) ADC_HandleTypeDef hadc1;
static uint16_t adc_buffer[2] = {0, 0};

void Adc_Init(void)
{
    // Bắt đầu DMA liên tục đọc 2 kênh ADC (Ga, Vô lăng)
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buffer, 2);
}

uint16_t Adc_ReadChannel(uint8_t Channel)
{
    // EPS dùng PA0 (Kênh 0) và PA2 (Kênh 2)
    // Map theo thứ tự rank của DMA: 
    // Rank 1: Channel 0 (PA0) -> adc_buffer[0]
    // Rank 2: Channel 2 (PA2) -> adc_buffer[1]
    if (Channel == 0) return adc_buffer[0];
    if (Channel == 2) return adc_buffer[1];
    
    return 0;
}
#endif // HAL_ADC_MODULE_ENABLED
