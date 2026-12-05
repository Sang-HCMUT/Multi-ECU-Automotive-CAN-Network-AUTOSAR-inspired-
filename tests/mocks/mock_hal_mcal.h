#ifndef MOCK_HAL_MCAL_H
#define MOCK_HAL_MCAL_H

#include <stdint.h>
#include <stdbool.h>
#include "Pwm.h"
#include "Dio.h"

typedef struct {
    uint32_t id;
    uint8_t  data[8];
    uint8_t  dlc;
} Mock_CanFrameType;

extern uint32_t mock_tick_ms;
extern uint16_t mock_adc_ch0;
extern uint16_t mock_adc_ch2;
extern Dio_LevelType mock_brake_btn;
extern float mock_accel_x_g;
extern float mock_accel_y_g;
extern float mock_accel_z_g;
extern bool mock_mpu_ok;

extern bool mock_pwm_active[6];
extern uint32_t mock_pwm_duty[6];

extern Mock_CanFrameType mock_can_tx_last;
extern uint32_t mock_can_tx_count;
extern uint32_t mock_det_error_count;
extern uint8_t mock_det_last_err;

void Mock_ResetAll(void);

#endif /* MOCK_HAL_MCAL_H */
