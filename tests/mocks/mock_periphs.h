#ifndef MOCK_PERIPHS_H
#define MOCK_PERIPHS_H
#include "stm32f1xx_hal.h"

extern CAN_HandleTypeDef hcan;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern ADC_HandleTypeDef hadc1;
extern I2C_HandleTypeDef hi2c2;
extern UART_HandleTypeDef huart1;

void MX_GPIO_Init(void);
void MX_DMA_Init(void);
void MX_CAN_Init(void);
void MX_TIM2_Init(void);
void MX_TIM3_Init(void);
void MX_ADC1_Init(void);
void MX_I2C2_Init(void);
void MX_USART1_UART_Init(void);
#endif
