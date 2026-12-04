#ifndef ECUM_H
#define ECUM_H

#include "../config/Com_PBcfg.h"

typedef struct {
    const Com_ConfigType* com_config;
    uint32_t              diag_can_id;
} EcuM_ConfigType;

/**
 * @brief Initialize BSW stack and register periodic BSW tasks into SchM.
 */
void EcuM_Init(const EcuM_ConfigType* config);

#endif /* ECUM_H */
