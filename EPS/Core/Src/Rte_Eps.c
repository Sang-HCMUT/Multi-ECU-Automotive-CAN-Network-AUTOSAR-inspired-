#include "Rte.h"
#include "Com.h"
#include "../../../common/mcal/Adc.h"
#include "Dio.h"
#include <stddef.h>

#define EPS_PDU_TX_ABS_CTRL      0U
#define EPS_PDU_RX_AIRBAG_STATUS 0U

static uint8_t rte_airbag_deploy = 0U;

static void Rte_OnComRx(uint16_t pdu_id, const uint8_t* data, uint8_t dlc)
{
    if (pdu_id == EPS_PDU_RX_AIRBAG_STATUS && dlc >= 1U) {
        rte_airbag_deploy = data[0];
    }
}

void Rte_Init(void)
{
    Adc_Init();
    Com_RegisterRxCallback(Rte_OnComRx, NULL);
}

uint16_t Rte_Get_ThrottleRaw(void)
{
    return Adc_ReadChannel(0U);
}

uint16_t Rte_Get_SteeringRaw(void)
{
    return Adc_ReadChannel(2U);
}

uint16_t Rte_Get_BrakeRaw(void)
{
    return (Dio_ReadChannel(DIO_CH_BRAKE_BTN) == DIO_LOW) ? 4095U : 0U;
}

uint8_t Rte_Get_EmergencyState(void)
{
    return rte_airbag_deploy;
}

void Rte_Write_AbsCtrl(uint16_t adc, uint8_t brake, uint8_t dir)
{
    uint8_t payload[4];
    payload[0] = (uint8_t)(adc & 0xFFU);
    payload[1] = (uint8_t)((adc >> 8) & 0x0FU);
    payload[2] = brake;
    payload[3] = dir;
    Com_SendPdu(EPS_PDU_TX_ABS_CTRL, payload, 4U);
}
