#include <stdio.h>
#include <assert.h>
#include "mock_hal_mcal.h"
#include "EcuM.h"
#include "Rte.h"
#include "App_Eps.h"
#include "CanIf.h"

extern const EcuM_ConfigType EcuM_Config_Eps;

static void send_airbag_status(uint8_t deploy, uint8_t seq)
{
    uint8_t frame[2] = { deploy, seq };
    CanIf_RxIndication(0x010U, frame, 2U);
    CanIf_MainFunction();
}

static void test_eps_normal_and_crash_override(void)
{
    Mock_ResetAll();
    EcuM_Init(&EcuM_Config_Eps);
    Rte_Init();
    App_Eps_Init();

    assert(mock_pwm_active[PWM_CH_EPS_SERVO] == true);

    /* Normal active driving: throttle ~50%, brake released */
    mock_adc_ch0 = 2048U;
    mock_adc_ch2 = 2500U;
    mock_brake_btn = DIO_HIGH;
    mock_tick_ms = 60U;
    App_Eps_MainFunction();

    assert(mock_can_tx_last.id == 0x100U);
    assert(mock_can_tx_last.dlc == 5U);
    uint16_t tx_adc = (uint16_t)(mock_can_tx_last.data[0] | ((mock_can_tx_last.data[1] & 0x0FU) << 8));
    assert(tx_adc == 2048U);
    assert(mock_can_tx_last.data[2] == 0U);

    /* Airbag crash 0x010[1]: servo PWM stops, TX forced to throttle=0, brake=100% */
    send_airbag_status(1U, 0U);
    mock_tick_ms += 60U;
    App_Eps_MainFunction();

    assert(mock_pwm_active[PWM_CH_EPS_SERVO] == false);
    assert(mock_can_tx_last.id == 0x100U);
    tx_adc = (uint16_t)(mock_can_tx_last.data[0] | ((mock_can_tx_last.data[1] & 0x0FU) << 8));
    assert(tx_adc == 0U);
    assert(mock_can_tx_last.data[2] == 100U);

    printf("[PASS] test_eps_normal_and_crash_override\n");
}

int main(void)
{
    test_eps_normal_and_crash_override();
    printf("All EPS fail-safe tests passed.\n");
    return 0;
}
