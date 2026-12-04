#ifndef CAN_DRV_H
#define CAN_DRV_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Initialize the CAN hardware (bxCAN)
 * @param  baudrate: CAN baudrate in kbps (e.g. 500)
 * @retval true if success, false otherwise
 */
bool Can_Drv_Init(uint32_t baudrate);

/**
 * @brief  Transmit a CAN frame
 * @param  id: 11-bit CAN ID
 * @param  data: pointer to data payload
 * @param  dlc: data length code (0-8)
 * @retval true if message added to transmit mailbox, false if mailboxes full
 */
bool Can_Drv_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc);

/**
 * @brief  Read the CAN Error Status Register (CAN_ESR)
 * @param  tec: pointer to store Transmit Error Counter
 * @param  rec: pointer to store Receive Error Counter
 * @param  lec: pointer to store Last Error Code
 * @param  boff: pointer to store Bus-Off flag
 */
void Can_Drv_GetErrorStatus(uint8_t* tec, uint8_t* rec, uint8_t* lec, bool* boff);

/**
 * @brief Callback function to be called from the RX Interrupt handler.
 *        This should be implemented by the upper layer (CanIf).
 */
extern void CanIf_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc);

#endif /* CAN_DRV_H */
