#ifndef COM_H
#define COM_H

#include <stdint.h>
#include <stdbool.h>
#include "../config/Com_PBcfg.h"

/**
 * @brief Initialize COM layer with node-specific post-build PDU configuration.
 */
void Com_Init(const Com_ConfigType* config);

/**
 * @brief Register upper-layer (RTE) callbacks for RX PDU indication and timeout.
 */
void Com_RegisterRxCallback(Com_RxCallbackType rx_cb, Com_TimeoutCallbackType timeout_cb);

/**
 * @brief Transmit a configured PDU by its local PDU ID.
 */
bool Com_SendPdu(uint16_t pdu_id, const uint8_t* data, uint8_t dlc);

/**
 * @brief Indication from CanIf that a CAN frame was received.
 */
void Com_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc);

/**
 * @brief Periodic function to monitor RX PDU timeouts.
 */
void Com_MainFunction(void);

#endif /* COM_H */
