#ifndef CANIF_H
#define CANIF_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize CAN Interface and RX queue
 */
void CanIf_Init(void);

/**
 * @brief Transmit a CAN frame through CAN Driver
 */
bool CanIf_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc);

/**
 * @brief Called from CAN RX ISR: enqueues frame into lock-free SPSC ring buffer
 */
void CanIf_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc);

/**
 * @brief Called from main loop (SchM): drains RX queue and dispatches to COM
 */
void CanIf_MainFunction(void);

/**
 * @brief Return total number of dropped CAN RX frames due to queue overflow
 */
uint32_t CanIf_GetRxOverflowCount(void);

#endif /* CANIF_H */
