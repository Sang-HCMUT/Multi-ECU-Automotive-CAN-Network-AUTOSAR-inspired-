#ifndef COM_PBCFG_H
#define COM_PBCFG_H

#include "../base/Std_Types.h"

typedef void (*Com_RxCallbackType)(uint16_t pdu_id, const uint8_t* data, uint8_t dlc);
typedef void (*Com_TimeoutCallbackType)(uint16_t pdu_id);

typedef struct {
    uint16_t pdu_id;
    uint32_t can_id;
    uint8_t  dlc;
    bool     append_seq;
} Com_TxPduConfigType;

typedef struct {
    uint16_t pdu_id;
    uint32_t can_id;
    uint8_t  expected_dlc;
    bool     check_seq;
    uint32_t timeout_ms;
} Com_RxPduConfigType;

typedef struct {
    uint8_t                    node_id;
    uint32_t                   fota_cmd_can_id;
    const Com_TxPduConfigType* tx_pdus;
    uint8_t                    tx_count;
    const Com_RxPduConfigType* rx_pdus;
    uint8_t                    rx_count;
} Com_ConfigType;

#endif /* COM_PBCFG_H */
