#ifndef FLASH_IF_H
#define FLASH_IF_H

#include <stdint.h>

#define APP_START_ADDRESS       0x08004000
#define APP_END_ADDRESS         0x0800F7FF
#define METADATA_START_ADDRESS  0x0800F800

typedef struct {
    uint32_t AppValidFlag; // 0 = Invalid, 1 = Valid
    uint32_t FirmwareCRC32;
    uint32_t FirmwareSize;
    uint32_t NodeId;       // 0/0xFFFFFFFF = Unassigned, 1 = EPS, 2 = ABS, 3 = Airbag
} BootMetadata_t;

void Flash_Init(void);
uint8_t Flash_EraseAppRegion(void);
uint8_t Flash_EraseMetadataRegion(void);
uint8_t Flash_WriteData(uint32_t address, const uint8_t *data, uint32_t length);
uint8_t Flash_WriteMetadata(BootMetadata_t *metadata);
void Flash_ReadMetadata(BootMetadata_t *metadata);

#endif /* FLASH_IF_H */
