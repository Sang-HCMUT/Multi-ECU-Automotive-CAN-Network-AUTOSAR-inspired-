#ifndef ADC_H
#define ADC_H

#include "../base/Std_Types.h"

// Initialize ADC hardware
void Adc_Init(void);

// Read from a specific ADC channel (mapped by index/enum)
uint16_t Adc_ReadChannel(uint8_t Channel);

#endif // ADC_H
