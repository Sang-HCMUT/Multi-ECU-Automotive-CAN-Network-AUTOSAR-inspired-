#include "App_Eps.h"
#include "Rte.h"
#include "../../common/mcal/Gpt.h"
#include "../../common/mcal/Pwm.h"
#include <stdio.h>

static uint32_t last_can_tx_time = 0;
static uint32_t last_log_time = 0;
static uint32_t last_active_time = 0;
static uint8_t is_idle_mode = 0;
static uint8_t prev_emergency_stop = 0;
static uint32_t last_duty = 1500;
static uint16_t last_adc_values[2] = {0, 0};

static const uint16_t ADC_NOISE_THRESHOLD = 20;
static const uint32_t IDLE_TIMEOUT_MS = 3000;

static long map(long x, long in_min, long in_max, long out_min, long out_max)
{
    if (in_max == in_min) {
        return out_min;
    }
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void App_Eps_Init(void)
{
    last_active_time = Gpt_GetTimeElapsed();
    Pwm_Init(PWM_CH_EPS_SERVO);
}

void App_Eps_MainFunction(void)
{
    uint32_t now = Gpt_GetTimeElapsed();
    uint16_t steering_raw = Rte_Get_SteeringRaw();
    uint16_t brake_raw = Rte_Get_BrakeRaw();

    uint8_t activity_detected = 0;
    int diff_steering = (int)steering_raw - (int)last_adc_values[0];
    int diff_brake = (int)brake_raw - (int)last_adc_values[1];

    if (diff_steering > ADC_NOISE_THRESHOLD || diff_steering < -ADC_NOISE_THRESHOLD) {
        activity_detected = 1;
        last_adc_values[0] = steering_raw;
    }
    if (diff_brake > ADC_NOISE_THRESHOLD || diff_brake < -ADC_NOISE_THRESHOLD) {
        activity_detected = 1;
        last_adc_values[1] = brake_raw;
    }

    uint8_t eps_emergency_stop = Rte_Get_EmergencyState();

    if (eps_emergency_stop && !prev_emergency_stop) {
        if (!is_idle_mode) {
            Pwm_DeInit(PWM_CH_EPS_SERVO);
        }
    } else if (!eps_emergency_stop && prev_emergency_stop) {
        if (!is_idle_mode) {
            Pwm_Init(PWM_CH_EPS_SERVO);
            Pwm_SetDutyCycle(PWM_CH_EPS_SERVO, last_duty);
        }
    }
    prev_emergency_stop = eps_emergency_stop;

    if (activity_detected) {
        last_active_time = now;
        if (is_idle_mode && !eps_emergency_stop) {
            is_idle_mode = 0;
            Pwm_Init(PWM_CH_EPS_SERVO);
            Pwm_SetDutyCycle(PWM_CH_EPS_SERVO, last_duty);
            printf("[EPS] Wake up\r\n");
        }
    } else {
        if (!is_idle_mode && (now - last_active_time > IDLE_TIMEOUT_MS)) {
            is_idle_mode = 1;
            Pwm_DeInit(PWM_CH_EPS_SERVO);
            printf("[EPS] Enter idle mode\r\n");
        }
    }

    /* Servo steering control: EMA filter + deadband + slew-rate limiter */
    static uint32_t last_eps_update = 0;
    if (!is_idle_mode && !eps_emergency_stop && (now - last_eps_update >= 20)) {
        last_eps_update = now;

        static float smoothed_adc = 2048.0f;
        smoothed_adc = (0.15f * steering_raw) + (0.85f * smoothed_adc);

        uint32_t target_duty = (uint32_t)map((uint16_t)smoothed_adc, 0, 4095, 1000, 2000);
        int32_t diff = (int32_t)target_duty - (int32_t)last_duty;

        if (diff > 5 || diff < -5) {
            if (diff > 30) {
                last_duty += 30;
            } else if (diff < -30) {
                last_duty -= 30;
            } else {
                last_duty = target_duty;
            }
            Pwm_SetDutyCycle(PWM_CH_EPS_SERVO, last_duty);
        }
    }

    uint32_t tx_interval = is_idle_mode ? 500 : 50;
    if (now - last_can_tx_time >= tx_interval) {
        last_can_tx_time = now;

        uint16_t throttle_raw = Rte_Get_ThrottleRaw();
        uint16_t throttle_adc = throttle_raw;
        uint8_t throttle_percent = (uint8_t)map(throttle_raw, 0, 4095, 0, 100);
        uint8_t brake_percent = (uint8_t)map(brake_raw, 0, 4095, 0, 100);
        uint8_t steering_can = (uint8_t)map(steering_raw, 0, 4095, 0, 255);

        if (eps_emergency_stop) {
            throttle_percent = 0;
            throttle_adc = 0;
            brake_percent = 100;
        }

        if (!is_idle_mode && (now - last_log_time >= 500U)) {
            last_log_time = now;
            printf("[EPS] Steer=%u Throttle=%u%% Brake=%u%% CAN_Steer=%u\r\n",
                   steering_raw, throttle_percent, brake_percent, steering_can);
        }

        Rte_Write_AbsCtrl(throttle_adc, brake_percent, 0);
    }
}
