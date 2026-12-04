#include "Rte.h"
#include "Com.h"
#include "Mpu6050.h"
#include <stddef.h>

#define AIRBAG_PDU_TX_STATUS 0U

void Rte_Init(void)
{
    Mpu6050_Init();
    Com_RegisterRxCallback(NULL, NULL);
}

bool Rte_Read_Accel(float* ax, float* ay, float* az)
{
    Mpu6050_AccelDataType d;
    if (!Mpu6050_ReadAccel(&d)) {
        if (ax) *ax = 0.0f;
        if (ay) *ay = 0.0f;
        if (az) *az = 0.0f;
        return false;
    }
    if (ax) *ax = d.ax_g;
    if (ay) *ay = d.ay_g;
    if (az) *az = d.az_g;
    return true;
}

void Rte_Write_AirbagStatus(uint8_t deploy)
{
    Com_SendPdu(AIRBAG_PDU_TX_STATUS, &deploy, 1U);
}
