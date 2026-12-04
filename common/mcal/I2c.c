#include "I2c.h"
#include "stm32f1xx_hal.h"

#ifdef HAL_I2C_MODULE_ENABLED

__attribute__((weak)) I2C_HandleTypeDef hi2c1;

void I2c_Init(void)
{
    // Cấu hình bổ sung nếu cần thiết
}

bool I2c_ReadRegister(uint16_t DevAddress, uint16_t MemAddress, uint8_t *pData, uint16_t Size)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, DevAddress, MemAddress, I2C_MEMADD_SIZE_8BIT, pData, Size, 100);
    return (status == HAL_OK);
}

bool I2c_WriteRegister(uint16_t DevAddress, uint16_t MemAddress, uint8_t *pData, uint16_t Size)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&hi2c1, DevAddress, MemAddress, I2C_MEMADD_SIZE_8BIT, pData, Size, 100);
    return (status == HAL_OK);
}
#endif // HAL_I2C_MODULE_ENABLED
