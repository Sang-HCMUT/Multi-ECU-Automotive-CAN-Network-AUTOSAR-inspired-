#ifndef I2C_H
#define I2C_H

#include "../base/Std_Types.h"

// Initialize I2C hardware
void I2c_Init(void);

// Read bytes from an I2C device register
bool I2c_ReadRegister(uint16_t DevAddress, uint16_t MemAddress, uint8_t *pData, uint16_t Size);

// Write bytes to an I2C device register
bool I2c_WriteRegister(uint16_t DevAddress, uint16_t MemAddress, uint8_t *pData, uint16_t Size);

#endif // I2C_H
