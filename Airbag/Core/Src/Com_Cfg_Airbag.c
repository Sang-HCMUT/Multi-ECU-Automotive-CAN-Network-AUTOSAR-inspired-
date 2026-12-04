#include "EcuM.h"
#include <stddef.h>

static const Com_TxPduConfigType airbag_tx_pdus[] = {
    { .pdu_id = 0U, .can_id = 0x010U, .dlc = 2U, .append_seq = true }
};

static const Com_ConfigType airbag_com_config = {
    .node_id = 3U,
    .fota_cmd_can_id = 0x402U,
    .tx_pdus = airbag_tx_pdus,
    .tx_count = 1U,
    .rx_pdus = NULL,
    .rx_count = 0U
};

const EcuM_ConfigType EcuM_Config_Airbag = {
    .com_config = &airbag_com_config,
    .diag_can_id = 0x213U
};
