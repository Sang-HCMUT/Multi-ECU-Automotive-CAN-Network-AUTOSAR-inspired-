#include "EcuM.h"

static const Com_TxPduConfigType abs_tx_pdus[] = {
    { .pdu_id = 0U, .can_id = 0x101U, .dlc = 4U, .append_seq = true }
};

static const Com_RxPduConfigType abs_rx_pdus[] = {
    { .pdu_id = 0U, .can_id = 0x100U, .expected_dlc = 5U, .check_seq = true, .timeout_ms = 300U },
    { .pdu_id = 1U, .can_id = 0x010U, .expected_dlc = 2U, .check_seq = true, .timeout_ms = 0U }
};

static const Com_ConfigType abs_com_config = {
    .node_id = 2U,
    .fota_cmd_can_id = 0x402U,
    .tx_pdus = abs_tx_pdus,
    .tx_count = 1U,
    .rx_pdus = abs_rx_pdus,
    .rx_count = 2U
};

const EcuM_ConfigType EcuM_Config_Abs = {
    .com_config = &abs_com_config,
    .diag_can_id = 0x212U
};
