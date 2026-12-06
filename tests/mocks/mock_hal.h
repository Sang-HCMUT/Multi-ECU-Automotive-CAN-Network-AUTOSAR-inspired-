#ifndef MOCK_HAL_CTRL_H
#define MOCK_HAL_CTRL_H

#include "stm32f1xx_hal.h"
#include "mock_periphs.h"
#include <stdbool.h>

extern uint32_t mock_tick_ms;
extern bool mock_pwm_running[2][4]; /* [0]=tim2, [1]=tim3 */

extern uint32_t mock_can_tx_id;
extern uint8_t  mock_can_tx_dlc;
extern uint8_t  mock_can_tx_data[8];
extern uint32_t mock_can_tx_count;

extern CAN_RxHeaderTypeDef mock_can_rx_hdr;
extern uint8_t mock_can_rx_data[8];
extern bool mock_can_rx_pending;

extern uint8_t mock_mpu_raw[6];
extern bool mock_i2c_ok;

void Mock_Reset(void);
void Mock_InjectCanRx(uint32_t std_id, const uint8_t *data, uint8_t dlc);
void Mock_SetAccelG(float ax_g, float ay_g, float az_g);

#endif
