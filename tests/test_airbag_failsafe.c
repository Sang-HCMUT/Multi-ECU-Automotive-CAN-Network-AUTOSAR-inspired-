#include <stdio.h>
#include <assert.h>
#include "mock_hal_mcal.h"
#include "EcuM.h"
#include "Rte.h"
#include "App_Airbag.h"

extern const EcuM_ConfigType EcuM_Config_Airbag;

static void test_airbag_crash_broadcast_and_buzzer(void)
{
    Mock_ResetAll();
    EcuM_Init(&EcuM_Config_Airbag);
    Rte_Init();
    App_Airbag_Init();

    /* Init sends safe status 0x010[0] and keeps buzzer off (65535) */
    assert(mock_can_tx_last.id == 0x010U);
    assert(mock_can_tx_last.data[0] == 0U);
    assert(mock_pwm_duty[PWM_CH_AIRBAG_BUZZER] == 65535U);

    /* Normal 1.0g at 500 ms -> safe heartbeat */
    mock_accel_x_g = 0.0f;
    mock_accel_y_g = 0.0f;
    mock_accel_z_g = 1.0f;
    mock_tick_ms = 500U;
    App_Airbag_MainFunction();
    assert(mock_can_tx_last.data[0] == 0U);
    assert(mock_pwm_duty[PWM_CH_AIRBAG_BUZZER] == 65535U);

    /* Impact > 1.5g -> buzzer ON (0) and 0x010[1] broadcast every 100 ms */
    mock_accel_x_g = 2.0f;
    mock_tick_ms = 600U;
    App_Airbag_MainFunction();
    assert(mock_pwm_duty[PWM_CH_AIRBAG_BUZZER] == 0U);
    assert(mock_can_tx_last.id == 0x010U);
    assert(mock_can_tx_last.data[0] == 1U);

    /* After 5000 ms -> buzzer turns off (65535), emergency 0x010[1] keeps broadcasting */
    mock_tick_ms = 5700U;
    App_Airbag_MainFunction();
    assert(mock_pwm_duty[PWM_CH_AIRBAG_BUZZER] == 65535U);
    assert(mock_can_tx_last.data[0] == 1U);

    printf("[PASS] test_airbag_crash_broadcast_and_buzzer\n");
}

int main(void)
{
    test_airbag_crash_broadcast_and_buzzer();
    printf("All Airbag fail-safe tests passed.\n");
    return 0;
}
