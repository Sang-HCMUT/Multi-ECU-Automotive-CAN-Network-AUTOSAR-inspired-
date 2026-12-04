#include "Det.h"
#include <stdio.h>

void Det_ReportError(uint16_t ModuleId, uint8_t InstanceId, uint8_t ApiId, uint8_t ErrorId)
{
    // Log the error via UART or store it in memory
    printf("[DET] Error reported! Module: %u, Instance: %u, API: %u, Error: %u\r\n", 
           ModuleId, InstanceId, ApiId, ErrorId);
}
