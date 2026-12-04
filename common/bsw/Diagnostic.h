#ifndef DIAGNOSTIC_H
#define DIAGNOSTIC_H

#include <stdint.h>

/**
 * @brief Initialize Diagnostic layer with node's CAN diagnostic ID.
 */
void Diagnostic_Init(uint32_t diagnostic_id);

/**
 * @brief Periodic function (100ms) to collect and transmit CAN error status.
 */
void Diagnostic_MainFunction(void);

#endif /* DIAGNOSTIC_H */
