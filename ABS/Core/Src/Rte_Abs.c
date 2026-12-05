#include "Rte.h"
#include "Com.h"
#include "Gpt.h"

#define ABS_PDU_TX_SPEED         0U
#define ABS_PDU_RX_CTRL          0U
#define ABS_PDU_RX_AIRBAG_STATUS 1U

static uint16_t rte_abs_adc = 0U;
static uint8_t  rte_abs_brake = 0U;
static uint8_t  rte_abs_dir = 0U;
static uint32_t rte_abs_rx_tick = 0U;
static uint8_t  rte_airbag_deploy = 0U;

static void Rte_OnComRx(uint16_t pdu_id, const uint8_t* data, uint8_t dlc)
{
    if (pdu_id == ABS_PDU_RX_CTRL && dlc >= 4U) {
        rte_abs_adc = (uint16_t)(data[0] | ((data[1] & 0x0FU) << 8));
        rte_abs_brake = data[2];
        rte_abs_dir = data[3];
        rte_abs_rx_tick = Gpt_GetTimeElapsed();
    } else if (pdu_id == ABS_PDU_RX_AIRBAG_STATUS && dlc >= 1U) {
        rte_airbag_deploy = data[0];
    }
}

static void Rte_OnComTimeout(uint16_t pdu_id)
{
    if (pdu_id == ABS_PDU_RX_CTRL) {
        rte_abs_adc = 0U;
        rte_abs_brake = 100U;
        rte_abs_dir = 0U;
    }
}

void Rte_Init(void)
{
    rte_abs_adc = 0U;
    rte_abs_brake = 0U;
    rte_abs_dir = 0U;
    rte_abs_rx_tick = 0U;
    rte_airbag_deploy = 0U;
    Com_RegisterRxCallback(Rte_OnComRx, Rte_OnComTimeout);
}

void Rte_Read_AbsCtrl(uint16_t* adc, uint8_t* brake, uint8_t* dir)
{
    if (adc)   *adc = rte_abs_adc;
    if (brake) *brake = rte_abs_brake;
    if (dir)   *dir = rte_abs_dir;
}

uint32_t Rte_Get_AbsRxTick(void)
{
    return rte_abs_rx_tick;
}

uint8_t Rte_Get_EmergencyState(void)
{
    return rte_airbag_deploy;
}

void Rte_Write_AbsSpeed(uint8_t w1, uint8_t w2, uint8_t state)
{
    uint8_t payload[3] = { w1, w2, state };
    Com_SendPdu(ABS_PDU_TX_SPEED, payload, 3U);
}
