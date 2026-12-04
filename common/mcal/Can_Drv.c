#include "Can_Drv.h"
#include "stm32f1xx_hal.h"

#ifdef HAL_CAN_MODULE_ENABLED

__attribute__((weak)) CAN_HandleTypeDef hcan;

bool Can_Drv_Init(uint32_t baudrate)
{
    (void)baudrate; /* Configured via MX_CAN_Init() (500 kbps @ 36 MHz APB1) */

    CAN_FilterTypeDef filter = {0};
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0x0000;
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0x0000;
    filter.FilterMaskIdLow = 0x0000;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK) {
        return false;
    }

    if (HAL_CAN_Start(&hcan) != HAL_OK) {
        return false;
    }

    if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) {
        return false;
    }

    return true;
}

bool Can_Drv_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc)
{
    if (data == NULL || dlc > 8U) {
        return false;
    }

    if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U) {
        return false;
    }

    CAN_TxHeaderTypeDef tx_header = {0};
    tx_header.StdId = id & 0x7FFU;
    tx_header.ExtId = 0;
    tx_header.IDE = CAN_ID_STD;
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = dlc;
    tx_header.TransmitGlobalTime = DISABLE;

    uint32_t tx_mailbox = 0;
    return (HAL_CAN_AddTxMessage(&hcan, &tx_header, (uint8_t*)data, &tx_mailbox) == HAL_OK);
}

void Can_Drv_GetErrorStatus(uint8_t* tec, uint8_t* rec, uint8_t* lec, bool* boff)
{
    uint32_t esr = hcan.Instance->ESR;

    if (tec != NULL) {
        *tec = (uint8_t)((esr & CAN_ESR_TEC_Msk) >> CAN_ESR_TEC_Pos);
    }
    if (rec != NULL) {
        *rec = (uint8_t)((esr & CAN_ESR_REC_Msk) >> CAN_ESR_REC_Pos);
    }
    if (lec != NULL) {
        *lec = (uint8_t)((esr & CAN_ESR_LEC_Msk) >> CAN_ESR_LEC_Pos);
    }
    if (boff != NULL) {
        *boff = ((esr & CAN_ESR_BOFF) != 0U);
    }
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef* hcan_ptr)
{
    if (hcan_ptr == NULL || hcan_ptr->Instance != CAN1) {
        return;
    }

    CAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];

    while (HAL_CAN_GetRxFifoFillLevel(hcan_ptr, CAN_RX_FIFO0) > 0U) {
        if (HAL_CAN_GetRxMessage(hcan_ptr, CAN_RX_FIFO0, &rx_header, rx_data) == HAL_OK) {
            if (rx_header.IDE == CAN_ID_STD) {
                CanIf_RxIndication(rx_header.StdId, rx_data, (uint8_t)rx_header.DLC);
            }
        } else {
            break;
        }
    }
}

#else

bool Can_Drv_Init(uint32_t baudrate) { (void)baudrate; return false; }
bool Can_Drv_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc) { (void)id; (void)data; (void)dlc; return false; }
void Can_Drv_GetErrorStatus(uint8_t* tec, uint8_t* rec, uint8_t* lec, bool* boff)
{
    if (tec) *tec = 0;
    if (rec) *rec = 0;
    if (lec) *lec = 0;
    if (boff) *boff = false;
}

#endif /* HAL_CAN_MODULE_ENABLED */
