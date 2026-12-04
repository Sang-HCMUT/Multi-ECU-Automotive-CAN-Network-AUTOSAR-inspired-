#include "EcuM.h"

static const Com_TxPduConfigType eps_tx_pdus[] = {
    { .pdu_id = 0U, .can_id = 0x100U, .dlc = 5U, .append_seq = true }
};

static const Com_RxPduConfigType eps_rx_pdus[] = {
    { .pdu_id = 0U, .can_id = 0x010U, .expected_dlc = 2U, .check_seq = true, .timeout_ms = 0U }
};

static const Com_ConfigType eps_com_config = {
    .node_id = 1U,
    .fota_cmd_can_id = 0x402U,
    .tx_pdus = eps_tx_pdus,
    .tx_count = 1U,
    .rx_pdus = eps_rx_pdus,
    .rx_count = 1U
};

const EcuM_ConfigType EcuM_Config_Eps = {
    .com_config = &eps_com_config,
    .diag_can_id = 0x211U
};
