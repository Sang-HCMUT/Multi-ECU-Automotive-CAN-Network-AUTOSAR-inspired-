#ifndef RTE_H
#define RTE_H

#include <stdint.h>

void Rte_Init(void);

void     Rte_Read_AbsCtrl(uint16_t* adc, uint8_t* brake, uint8_t* dir);
uint32_t Rte_Get_AbsRxTick(void);
uint8_t  Rte_Get_EmergencyState(void);
void     Rte_Write_AbsSpeed(uint8_t w1, uint8_t w2, uint8_t state);

#endif /* RTE_H */
