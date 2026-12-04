#ifndef RTE_H
#define RTE_H

#include <stdint.h>
#include <stdbool.h>

void Rte_Init(void);

bool Rte_Read_Accel(float* ax, float* ay, float* az);
void Rte_Write_AirbagStatus(uint8_t deploy);

#endif /* RTE_H */
