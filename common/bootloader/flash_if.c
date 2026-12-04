#include "flash_if.h"
#include "stm32f1xx_hal.h"
#include <string.h>

void Flash_Init(void) {
    HAL_FLASH_Unlock();
}

uint8_t Flash_EraseAppRegion(void) {
    FLASH_EraseInitTypeDef eraseInitStruct;
    uint32_t pageError = 0;

    // STM32F103C8 has 1KB per page. 
    // App Region: 0x08004000 to 0x0800F7FF -> Pages 16 to 61 (46 Pages)
    eraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseInitStruct.PageAddress = APP_START_ADDRESS;
    eraseInitStruct.NbPages = 46; 

    if (HAL_FLASHEx_Erase(&eraseInitStruct, &pageError) != HAL_OK) {
        return 0; // Error
    }
    return 1; // Success
}

uint8_t Flash_EraseMetadataRegion(void) {
    FLASH_EraseInitTypeDef eraseInitStruct;
    uint32_t pageError = 0;

    // Metadata Region: 0x0800F800 to 0x0800FFFF -> Pages 62 and 63 (2 Pages)
    eraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseInitStruct.PageAddress = METADATA_START_ADDRESS;
    eraseInitStruct.NbPages = 2; 

    if (HAL_FLASHEx_Erase(&eraseInitStruct, &pageError) != HAL_OK) {
        return 0;
    }
    return 1;
}

uint8_t Flash_WriteData(uint32_t address, const uint8_t *data, uint32_t length) {
    for (uint32_t i = 0; i < length; i += 4) {
        // Build 32-bit word (Little Endian)
        uint32_t word = 0xFFFFFFFF;
        if (i + 3 < length) {
            word = ((uint32_t)data[i+3] << 24) | ((uint32_t)data[i+2] << 16) | 
                   ((uint32_t)data[i+1] << 8) | data[i];
        } else {
            // Handle tail bytes
            uint8_t buf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
            memcpy(buf, &data[i], length - i);
            word = ((uint32_t)buf[3] << 24) | ((uint32_t)buf[2] << 16) | 
                   ((uint32_t)buf[1] << 8) | buf[0];
        }

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + i, word) != HAL_OK) {
            return 0; // Error
        }
    }
    return 1;
}

uint8_t Flash_WriteMetadata(BootMetadata_t *metadata) {
    Flash_EraseMetadataRegion();
    return Flash_WriteData(METADATA_START_ADDRESS, (uint8_t*)metadata, sizeof(BootMetadata_t));
}

void Flash_ReadMetadata(BootMetadata_t *metadata) {
    memcpy(metadata, (void*)METADATA_START_ADDRESS, sizeof(BootMetadata_t));
}
