#include "Diagnostic.h"
#include "../mcal/Can_Drv.h"
#include "CanIf.h"

static uint32_t diag_can_id = 0U;

void Diagnostic_Init(uint32_t diagnostic_id)
{
    diag_can_id = diagnostic_id;
}

void Diagnostic_MainFunction(void)
{
    if (diag_can_id == 0U) {
        return;
    }

    uint8_t tec = 0, rec = 0, lec = 0;
    bool boff = false;

    Can_Drv_GetErrorStatus(&tec, &rec, &lec, &boff);

    uint8_t payload[8] = {0};
    payload[0] = lec;
    payload[1] = tec;
    payload[2] = rec;

    bool ewgf = (tec >= 96U || rec >= 96U);
    bool epvf = (tec >= 128U || rec >= 128U);

    payload[3] = ewgf ? 1U : 0U;
    payload[4] = epvf ? 1U : 0U;
    payload[5] = boff ? 1U : 0U;

    uint8_t err_state = 0U;
    if (boff) err_state = 2U;
    else if (epvf) err_state = 1U;
    payload[6] = err_state;
    payload[7] = 1U; /* Controller Started */

    CanIf_Transmit(diag_can_id, payload, 8U);
}
