#include "Com.h"
#include "CanIf.h"
#include "../mcal/Gpt.h"
#include "../services/Det.h"
#include "stm32f1xx_hal.h"
#include <stddef.h>
#include <string.h>

#define COM_MAX_PDUS          8U
#define FOTA_MAGIC_KEY        0x5AU
#define MODULE_ID_COM         50U
#define API_ID_COM_SEND_PDU   0x01U
#define DET_E_PARAM_VALUE     0x02U

static const Com_ConfigType* com_cfg = NULL;
static Com_RxCallbackType com_rx_cb = NULL;
static Com_TimeoutCallbackType com_timeout_cb = NULL;

static uint8_t  tx_seq_counters[COM_MAX_PDUS];
static uint8_t  rx_expected_seq[COM_MAX_PDUS];
static uint32_t rx_lost_frames[COM_MAX_PDUS];
static uint32_t rx_last_tick[COM_MAX_PDUS];
static bool     rx_ever_received[COM_MAX_PDUS];
static bool     rx_timed_out[COM_MAX_PDUS];

void Com_Init(const Com_ConfigType* config)
{
    uint32_t now = Gpt_GetTimeElapsed();
    com_cfg = config;
    for (uint8_t i = 0U; i < COM_MAX_PDUS; i++) {
        tx_seq_counters[i] = 0U;
        rx_expected_seq[i] = 0U;
        rx_lost_frames[i] = 0U;
        rx_last_tick[i] = now;
        rx_ever_received[i] = false;
        rx_timed_out[i] = false;
    }
}

void Com_RegisterRxCallback(Com_RxCallbackType rx_cb, Com_TimeoutCallbackType timeout_cb)
{
    com_rx_cb = rx_cb;
    com_timeout_cb = timeout_cb;
}

bool Com_SendPdu(uint16_t pdu_id, const uint8_t* data, uint8_t dlc)
{
    if (com_cfg == NULL || data == NULL) {
        return false;
    }

    for (uint8_t i = 0U; i < com_cfg->tx_count && i < COM_MAX_PDUS; i++) {
        const Com_TxPduConfigType* tx = &com_cfg->tx_pdus[i];
        if (tx->pdu_id != pdu_id) {
            continue;
        }

        if (tx->dlc == 0U || tx->dlc > 8U) {
            Det_ReportError(MODULE_ID_COM, 0U, API_ID_COM_SEND_PDU, DET_E_PARAM_VALUE);
            return false;
        }

        uint8_t expected_payload = tx->append_seq ? (uint8_t)(tx->dlc - 1U) : tx->dlc;
        if (dlc != expected_payload) {
            Det_ReportError(MODULE_ID_COM, (uint8_t)pdu_id, API_ID_COM_SEND_PDU, DET_E_PARAM_VALUE);
            return false;
        }

        uint8_t frame[8] = {0};
        memcpy(frame, data, expected_payload);
        if (tx->append_seq) {
            frame[tx->dlc - 1U] = tx_seq_counters[i]++;
        }
        return CanIf_Transmit(tx->can_id, frame, tx->dlc);
    }

    return false;
}

void Com_RxIndication(uint32_t id, const uint8_t* data, uint8_t dlc)
{
    if (com_cfg == NULL || data == NULL) {
        return;
    }

    if (com_cfg->fota_cmd_can_id != 0U && id == com_cfg->fota_cmd_can_id && dlc >= 2U) {
        if (com_cfg->node_id != 0U && data[0] == com_cfg->node_id && data[1] == FOTA_MAGIC_KEY) {
            NVIC_SystemReset();
        }
        return;
    }

    for (uint8_t i = 0U; i < com_cfg->rx_count && i < COM_MAX_PDUS; i++) {
        const Com_RxPduConfigType* rx = &com_cfg->rx_pdus[i];
        if (rx->can_id != id || rx->expected_dlc != dlc) {
            continue;
        }

        if (rx->check_seq && dlc > 0U) {
            uint8_t seq = data[dlc - 1U];
            if (rx_ever_received[i] && seq != rx_expected_seq[i]) {
                rx_lost_frames[i]++;
            }
            rx_expected_seq[i] = (uint8_t)(seq + 1U);
        }

        rx_ever_received[i] = true;
        rx_timed_out[i] = false;
        rx_last_tick[i] = Gpt_GetTimeElapsed();

        if (com_rx_cb != NULL) {
            com_rx_cb(rx->pdu_id, data, dlc);
        }
        return;
    }
}

void Com_MainFunction(void)
{
    if (com_cfg == NULL || com_timeout_cb == NULL) {
        return;
    }

    uint32_t now = Gpt_GetTimeElapsed();
    for (uint8_t i = 0U; i < com_cfg->rx_count && i < COM_MAX_PDUS; i++) {
        const Com_RxPduConfigType* rx = &com_cfg->rx_pdus[i];
        if (rx->timeout_ms > 0U && !rx_timed_out[i] && (now - rx_last_tick[i]) > rx->timeout_ms) {
            rx_timed_out[i] = true;
            com_timeout_cb(rx->pdu_id);
        }
    }
}
