#include "EcuM.h"
#include "CanIf.h"
#include "Com.h"
#include "Diagnostic.h"
#include "../services/SchM.h"
#include <stddef.h>
#include <stdio.h>

void EcuM_Init(const EcuM_ConfigType* config)
{
    printf("[EcuM] Starting BSW Initialization...\r\n");

    SchM_Init();
    CanIf_Init();

    if (config != NULL) {
        Com_Init(config->com_config);
        Diagnostic_Init(config->diag_can_id);
    } else {
        Com_Init(NULL);
        Diagnostic_Init(0U);
    }

    SchM_AddTask(CanIf_MainFunction, 0U);
    SchM_AddTask(Com_MainFunction, 10U);
    SchM_AddTask(Diagnostic_MainFunction, 100U);

    printf("[EcuM] BSW Initialization Complete.\r\n");
}
