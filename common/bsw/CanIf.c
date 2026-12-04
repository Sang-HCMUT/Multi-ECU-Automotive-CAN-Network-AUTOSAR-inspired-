#include "CanIf.h"
#include "../mcal/Can_Drv.h"
#include "../services/Det.h"
#include <string.h>

#define CANIF_RX_QUEUE_SIZE     16U
#define MODULE_ID_CANIF         60U
#define API_ID_CANIF_RX_IND     0x01U
#define DET_E_BUFFER_OVERFLOW   0x03U

typedef struct {
    uint32_t id;
    uint8_t  data[8];
    uint8_t  dlc;
} CanIf_RxFrameType;

extern void Com_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc);

static CanIf_RxFrameType canif_rx_queue[CANIF_RX_QUEUE_SIZE];
static volatile uint8_t  rx_head = 0U;
static volatile uint8_t  rx_tail = 0U;
static volatile uint32_t canif_rx_overflow_cnt = 0U;
static volatile bool     canif_rx_overflow_pending = false;

void CanIf_Init(void)
{
    rx_head = 0U;
    rx_tail = 0U;
    canif_rx_overflow_cnt = 0U;
    canif_rx_overflow_pending = false;
    Can_Drv_Init(500U);
}

bool CanIf_Transmit(uint32_t id, const uint8_t* data, uint8_t dlc)
{
    return Can_Drv_Transmit(id, data, dlc);
}

/* Executed in ISR context: push frame into SPSC ring buffer without calling COM/RTE */
void CanIf_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc)
{
    if (data == NULL || dlc > 8U) {
        return;
    }

    uint8_t next_head = (uint8_t)((rx_head + 1U) % CANIF_RX_QUEUE_SIZE);
    if (next_head == rx_tail) {
        canif_rx_overflow_cnt++;
        canif_rx_overflow_pending = true;
        return;
    }

    canif_rx_queue[rx_head].id = id;
    canif_rx_queue[rx_head].dlc = dlc;
    memcpy(canif_rx_queue[rx_head].data, data, dlc);
    rx_head = next_head;
}

/* Executed in Main Loop context: safe for COM, RTE, and DET reporting */
void CanIf_MainFunction(void)
{
    if (canif_rx_overflow_pending) {
        canif_rx_overflow_pending = false;
        Det_ReportError(MODULE_ID_CANIF, 0U, API_ID_CANIF_RX_IND, DET_E_BUFFER_OVERFLOW);
    }

    while (rx_tail != rx_head) {
        CanIf_RxFrameType frame = canif_rx_queue[rx_tail];
        rx_tail = (uint8_t)((rx_tail + 1U) % CANIF_RX_QUEUE_SIZE);
        Com_RxIndication(frame.id, frame.data, frame.dlc);
    }
}

uint32_t CanIf_GetRxOverflowCount(void)
{
    return canif_rx_overflow_cnt;
}
