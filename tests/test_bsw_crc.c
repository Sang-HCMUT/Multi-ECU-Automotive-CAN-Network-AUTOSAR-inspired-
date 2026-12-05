#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "mock_hal_mcal.h"
#include "Com.h"
#include "CanIf.h"
#include "SchM.h"
#include "crc32.h"

static uint16_t last_rx_pdu = 0xFFFFU;
static uint8_t  last_rx_data[8] = {0};
static uint8_t  last_rx_dlc = 0U;
static uint32_t rx_cb_count = 0U;
static uint32_t timeout_cb_count = 0U;
static uint16_t last_timeout_pdu = 0xFFFFU;

static void Test_OnRx(uint16_t pdu_id, const uint8_t* data, uint8_t dlc)
{
    last_rx_pdu = pdu_id;
    last_rx_dlc = dlc;
    memcpy(last_rx_data, data, dlc);
    rx_cb_count++;
}

static void Test_OnTimeout(uint16_t pdu_id)
{
    last_timeout_pdu = pdu_id;
    timeout_cb_count++;
}

static void test_com_rx_timeout_and_seq(void)
{
    Mock_ResetAll();
    CanIf_Init();
    rx_cb_count = 0U;
    timeout_cb_count = 0U;

    static const Com_TxPduConfigType tx_pdus[] = {
        { .pdu_id = 0U, .can_id = 0x101U, .dlc = 4U, .append_seq = true }
    };
    static const Com_RxPduConfigType rx_pdus[] = {
        { .pdu_id = 0U, .can_id = 0x100U, .expected_dlc = 5U, .check_seq = true, .timeout_ms = 300U }
    };
    static const Com_ConfigType cfg = {
        .node_id = 2U, .fota_cmd_can_id = 0x402U,
        .tx_pdus = tx_pdus, .tx_count = 1U,
        .rx_pdus = rx_pdus, .rx_count = 1U
    };

    Com_Init(&cfg);
    Com_RegisterRxCallback(Test_OnRx, Test_OnTimeout);

    /* TX appends sequence counter at last byte */
    uint8_t tx_payload[3] = { 10U, 20U, 1U };
    assert(Com_SendPdu(0U, tx_payload, 3U) == true);
    assert(mock_can_tx_last.id == 0x101U);
    assert(mock_can_tx_last.dlc == 4U);
    assert(mock_can_tx_last.data[3] == 0U);

    assert(Com_SendPdu(0U, tx_payload, 3U) == true);
    assert(mock_can_tx_last.data[3] == 1U);

    /* Feed valid RX frame at t = 100 ms */
    mock_tick_ms = 100U;
    uint8_t rx_frame[5] = { 0x00U, 0x08U, 0U, 0U, 0U };
    CanIf_RxIndication(0x100U, rx_frame, 5U);
    CanIf_MainFunction();
    assert(rx_cb_count == 1U);
    assert(last_rx_pdu == 0U);

    /* At t = 350 ms (elapsed = 250 ms <= 300 ms): no timeout */
    mock_tick_ms = 350U;
    Com_MainFunction();
    assert(timeout_cb_count == 0U);

    /* At t = 405 ms (elapsed = 305 ms > 300 ms): timeout triggers */
    mock_tick_ms = 405U;
    Com_MainFunction();
    assert(timeout_cb_count == 1U);
    assert(last_timeout_pdu == 0U);

    printf("[PASS] test_com_rx_timeout_and_seq\n");
}

static void test_canif_ring_buffer_overflow(void)
{
    Mock_ResetAll();
    CanIf_Init();
    rx_cb_count = 0U;

    uint8_t frame[5] = { 1, 2, 3, 4, 0 };
    /* CANIF_RX_QUEUE_SIZE is 16 -> holds 15 items; 16th overflows */
    for (int i = 0; i < 16; i++) {
        frame[4] = (uint8_t)i;
        CanIf_RxIndication(0x100U, frame, 5U);
    }
    assert(CanIf_GetRxOverflowCount() == 1U);

    CanIf_MainFunction();
    assert(mock_det_error_count == 1U);
    assert(rx_cb_count == 15U);

    printf("[PASS] test_canif_ring_buffer_overflow\n");
}

static void test_bootloader_crc32(void)
{
    const uint8_t vec[] = "123456789";
    uint32_t crc = CRC32_Calculate(vec, 9U);
    assert(crc == 0xCBF43926UL);

    uint8_t fw[64];
    for (uint32_t i = 0; i < sizeof(fw); i++) {
        fw[i] = (uint8_t)(i * 3U + 7U);
    }
    uint32_t expected_crc = CRC32_Calculate(fw, sizeof(fw));
    fw[31] ^= 0x01U; /* Corrupt 1 bit */
    uint32_t corrupted_crc = CRC32_Calculate(fw, sizeof(fw));
    assert(corrupted_crc != expected_crc);

    printf("[PASS] test_bootloader_crc32\n");
}

int main(void)
{
    test_com_rx_timeout_and_seq();
    test_canif_ring_buffer_overflow();
    test_bootloader_crc32();
    printf("All BSW & CRC32 tests passed.\n");
    return 0;
}
