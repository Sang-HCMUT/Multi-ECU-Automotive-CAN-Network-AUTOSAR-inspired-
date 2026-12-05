#include "mock_hal_mcal.h"
#include "Gpt.h"
#include "Can_Drv.h"
#include "Adc.h"
#include "Mpu6050.h"
#include "Det.h"
#include <string.h>

uint32_t mock_tick_ms = 0U;
uint16_t mock_adc_ch0 = 0U;
uint16_t mock_adc_ch2 = 2048U;
Dio_LevelType mock_brake_btn = DIO_HIGH;
float mock_accel_x_g = 0.0f;
float mock_accel_y_g = 0.0f;
float mock_accel_z_g = 1.0f;
bool mock_mpu_ok = true;

bool mock_pwm_active[6] = {false};
uint32_t mock_pwm_duty[6] = {0U};

Mock_CanFrameType mock_can_tx_last = {0};
uint32_t mock_can_tx_count = 0U;
uint32_t mock_det_error_count = 0U;
uint8_t mock_det_last_err = 0U;

void Mock_ResetAll(void)
{
    mock_tick_ms = 0U;
    mock_adc_ch0 = 0U;
    mock_adc_ch2 = 2048U;
    mock_brake_btn = DIO_HIGH;
    mock_accel_x_g = 0.0f;
    mock_accel_y_g = 0.0f;
    mock_accel_z_g = 1.0f;
    mock_mpu_ok = true;
    memset(mock_pwm_active, 0, sizeof(mock_pwm_active));
    memset(mock_pwm_duty, 0, sizeof(mock_pwm_duty));
    memset(&mock_can_tx_last, 0, sizeof(mock_can_tx_last));
    mock_can_tx_count = 0U;
    mock_det_error_count = 0U;
    mock_det_last_err = 0U;
}

uint32_t Gpt_GetTimeElapsed(void)
{
    return mock_tick_ms;
}

void Gpt_Delay(uint32_t ms)
{
    mock_tick_ms += ms;
}

bool Can_Drv_Init(uint32_t baudrate)
{
    (void)baudrate;
    return true;
}

bool Can_Drv_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc)
{
    if (data == NULL || dlc > 8U) {
        return false;
    }
    mock_can_tx_last.id = id;
    mock_can_tx_last.dlc = dlc;
    memcpy(mock_can_tx_last.data, data, dlc);
    mock_can_tx_count++;
    return true;
}

void Can_Drv_GetErrorStatus(uint8_t* tec, uint8_t* rec, uint8_t* lec, bool* boff)
{
    if (tec) *tec = 0U;
    if (rec) *rec = 0U;
    if (lec) *lec = 0U;
    if (boff) *boff = false;
}

void Pwm_Init(Pwm_ChannelType Channel)
{
    if ((int)Channel >= 0 && (int)Channel < 6) {
        mock_pwm_active[Channel] = true;
    }
}

void Pwm_SetDutyCycle(Pwm_ChannelType Channel, uint32_t DutyCycle)
{
    if ((int)Channel >= 0 && (int)Channel < 6) {
        mock_pwm_duty[Channel] = DutyCycle;
    }
}

void Pwm_DeInit(Pwm_ChannelType Channel)
{
    if ((int)Channel >= 0 && (int)Channel < 6) {
        mock_pwm_active[Channel] = false;
    }
}

void Adc_Init(void) {}

uint16_t Adc_ReadChannel(uint8_t Channel)
{
    if (Channel == 0U) return mock_adc_ch0;
    if (Channel == 2U) return mock_adc_ch2;
    return 0U;
}

Dio_LevelType Dio_ReadChannel(Dio_ChannelType channel)
{
    if (channel == DIO_CH_BRAKE_BTN) {
        return mock_brake_btn;
    }
    return DIO_HIGH;
}

bool Mpu6050_Init(void)
{
    return true;
}

bool Mpu6050_ReadAccel(Mpu6050_AccelDataType* out_data)
{
    if (!mock_mpu_ok || out_data == NULL) {
        return false;
    }
    out_data->ax_g = mock_accel_x_g;
    out_data->ay_g = mock_accel_y_g;
    out_data->az_g = mock_accel_z_g;
    return true;
}

void Det_ReportError(uint16_t ModuleId, uint8_t InstanceId, uint8_t ApiId, uint8_t ErrorId)
{
    (void)ModuleId;
    (void)InstanceId;
    (void)ApiId;
    mock_det_error_count++;
    mock_det_last_err = ErrorId;
}
