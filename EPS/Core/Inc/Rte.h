#ifndef RTE_H
#define RTE_H

#include <stdint.h>

void Rte_Init(void);

uint16_t Rte_Get_ThrottleRaw(void);
uint16_t Rte_Get_SteeringRaw(void);
uint16_t Rte_Get_BrakeRaw(void);
uint8_t  Rte_Get_EmergencyState(void);
void     Rte_Write_AbsCtrl(uint16_t adc, uint8_t brake, uint8_t dir);

#endif /* RTE_H */
