#ifndef MPU6050_H
#define MPU6050_H

#include <stdbool.h>

typedef struct {
    float ax_g;
    float ay_g;
    float az_g;
} Mpu6050_AccelDataType;

/**
 * @brief Wake up MPU6050 from sleep mode via I2C.
 */
bool Mpu6050_Init(void);

/**
 * @brief Read 3-axis acceleration in g (+/- 2g scale).
 */
bool Mpu6050_ReadAccel(Mpu6050_AccelDataType* out_data);

#endif /* MPU6050_H */
