#include "Mpu6050.h"
#include "I2c.h"
#include "stm32f1xx_hal.h"
#include <stddef.h>

#ifdef HAL_I2C_MODULE_ENABLED

#define MPU6050_I2C_ADDR    (0x68U << 1)
#define MPU6050_REG_ACCEL_X 0x3BU
#define MPU6050_REG_PWR_1   0x6BU
#define MPU6050_SCALE_2G    16384.0f

bool Mpu6050_Init(void)
{
    uint8_t wakeup = 0x00U;
    return I2c_WriteRegister(MPU6050_I2C_ADDR, MPU6050_REG_PWR_1, &wakeup, 1U);
}

bool Mpu6050_ReadAccel(Mpu6050_AccelDataType* out_data)
{
    if (out_data == NULL) {
        return false;
    }

    uint8_t raw[6];
    if (!I2c_ReadRegister(MPU6050_I2C_ADDR, MPU6050_REG_ACCEL_X, raw, 6U)) {
        return false;
    }

    int16_t rx = (int16_t)((raw[0] << 8) | raw[1]);
    int16_t ry = (int16_t)((raw[2] << 8) | raw[3]);
    int16_t rz = (int16_t)((raw[4] << 8) | raw[5]);

    out_data->ax_g = (float)rx / MPU6050_SCALE_2G;
    out_data->ay_g = (float)ry / MPU6050_SCALE_2G;
    out_data->az_g = (float)rz / MPU6050_SCALE_2G;
    return true;
}

#else

bool Mpu6050_Init(void) { return false; }
bool Mpu6050_ReadAccel(Mpu6050_AccelDataType* out_data)
{
    if (out_data != NULL) {
        out_data->ax_g = 0.0f;
        out_data->ay_g = 0.0f;
        out_data->az_g = 0.0f;
    }
    return false;
}

#endif /* HAL_I2C_MODULE_ENABLED */
