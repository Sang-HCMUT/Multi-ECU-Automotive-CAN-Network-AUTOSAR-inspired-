#include <stdio.h>
#include <assert.h>
#include "stm32f1xx_hal.h"
#include "mock_hal_mcal.h"
#include "EcuM.h"
#include "Rte.h"
#include "App_Abs.h"
#include "CanIf.h"
#include "Com.h"

extern const EcuM_ConfigType EcuM_Config_Abs;
extern void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

static void send_eps_ctrl(uint16_t adc, uint8_t brake, uint8_t dir, uint8_t seq)
{
    uint8_t frame[5];
    frame[0] = (uint8_t)(adc & 0xFFU);
    frame[1] = (uint8_t)((adc >> 8) & 0x0FU);
    frame[2] = brake;
    frame[3] = dir;
    frame[4] = seq;
    CanIf_RxIndication(0x100U, frame, 5U);
    CanIf_MainFunction();
}

static void send_airbag_status(uint8_t deploy, uint8_t seq)
{
    uint8_t frame[2] = { deploy, seq };
    CanIf_RxIndication(0x010U, frame, 2U);
    CanIf_MainFunction();
}

static void test_abs_timeout_and_crash_failsafe(void)
{
    Mock_ResetAll();
    EcuM_Init(&EcuM_Config_Abs);
    Rte_Init();
    App_Abs_Init();

    /* 1. Feed throttle command and ramp soft-start */
    uint8_t seq = 0U;
    for (int i = 0; i < 6; i++) {
        mock_tick_ms += 50U;
        send_eps_ctrl(2000U, 0U, 0U, seq++);
        /* Simulate wheel rotation so stall monitor stays clear */
        for (int p = 0; p < 50; p++) {
            HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
            HAL_GPIO_EXTI_Callback(GPIO_PIN_5);
        }
        App_Abs_MainFunction();
    }
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] > 0U);
    assert(mock_pwm_duty[PWM_CH_ABS_R1A] > 0U);

    /* 2. Stop CAN 0x100 for > 300 ms -> RX timeout cuts PWM to 0 */
    mock_tick_ms += 350U;
    Com_MainFunction();
    App_Abs_MainFunction();
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] == 0U);
    assert(mock_pwm_duty[PWM_CH_ABS_L1B] == 0U);
    assert(mock_pwm_duty[PWM_CH_ABS_R1A] == 0U);
    assert(mock_pwm_duty[PWM_CH_ABS_R1B] == 0U);

    /* 3. Resume CAN 0x100, then trigger Airbag crash 0x010[1] -> motor stops */
    mock_tick_ms += 50U;
    send_eps_ctrl(2000U, 0U, 0U, seq++);
    App_Abs_MainFunction();
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] > 0U);

    mock_tick_ms += 20U;
    send_airbag_status(1U, 0U);
    App_Abs_MainFunction();
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] == 0U);
    assert(mock_pwm_duty[PWM_CH_ABS_R1A] == 0U);

    printf("[PASS] test_abs_timeout_and_crash_failsafe\n");
}

static void test_abs_stutter_braking(void)
{
    Mock_ResetAll();
    EcuM_Init(&EcuM_Config_Abs);
    Rte_Init();
    App_Abs_Init();

    /* Establish speed > 10 cm/s */
    mock_tick_ms = 50U;
    send_eps_ctrl(0U, 80U, 0U, 0U);
    for (int p = 0; p < 100; p++) {
        HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
        HAL_GPIO_EXTI_Callback(GPIO_PIN_5);
    }

    /* At now % 100 < 50 (t=120): brake PWM released (0) */
    mock_tick_ms = 120U;
    send_eps_ctrl(0U, 80U, 0U, 1U);
    App_Abs_MainFunction();
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] == 0U);

    /* At now % 100 >= 50 (t=170): keep speed > 10 cm/s -> brake PWM applied (30%) */
    mock_tick_ms = 170U;
    for (int p = 0; p < 100; p++) {
        HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
        HAL_GPIO_EXTI_Callback(GPIO_PIN_5);
    }
    send_eps_ctrl(0U, 80U, 0U, 2U);
    App_Abs_MainFunction();
    assert(mock_pwm_duty[PWM_CH_ABS_L1A] == (30U * 65535U) / 100U);

    printf("[PASS] test_abs_stutter_braking\n");
}

int main(void)
{
    test_abs_timeout_and_crash_failsafe();
    test_abs_stutter_braking();
    printf("All ABS fail-safe tests passed.\n");
    return 0;
}
