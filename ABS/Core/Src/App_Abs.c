#include "App_Abs.h"
#include "Rte.h"
#include "../../common/mcal/Gpt.h"
#include "../../common/mcal/Pwm.h"
#include "stm32f1xx_hal.h"
#include <stdio.h>

/* ============================================================
 *  Hardware Constants & Configurations
 * ============================================================ */
#define WHEEL_DIAMETER_MM 65.0f
#define WHEEL_CIRCUM_MM (3.1415926f * WHEEL_DIAMETER_MM)
#define COUNTS_PER_WHEEL_REV 937.2f // 11 * 21.3 * 4 (from original AbsNodeS)
#define CAN_RX_TIMEOUT_MS 300U
#define PWM_DEAD_ADC 10U
#define ADC_FULL_SCALE 4095U
#define MOTOR_NO_RESPONSE_LIMIT 5U

/* ============================================================
 *  Static Variables
 * ============================================================ */
static uint32_t last_log_tick = 0;
static uint32_t last_tick = 0;
static uint32_t motor_monitor_last_tick = 0;

static uint8_t wheel1_speed_cmps = 0;
static uint8_t wheel2_speed_cmps = 0;
static uint8_t motor_state = 0; // 0: STOP, 1: FWD, 2: REV, 3: BRAKE, 4: FAULT
static uint8_t motor_no_response_cnt = 0;
static uint32_t soft_start_duty = 0;

volatile uint32_t pulse_count_left = 0;
volatile uint32_t pulse_count_right = 0;

/* ============================================================
 *  EXTI Callback for Encoder (PA4, PA5)
 * ============================================================ */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == GPIO_PIN_4) {
        pulse_count_left++;
    } else if(GPIO_Pin == GPIO_PIN_5) {
        pulse_count_right++;
    }
}

/* ============================================================
 *  Initialization
 * ============================================================ */
void App_Abs_Init(void)
{
    Pwm_Init(PWM_CH_ABS_R1A);
    Pwm_Init(PWM_CH_ABS_R1B);
    Pwm_Init(PWM_CH_ABS_L1A);
    Pwm_Init(PWM_CH_ABS_L1B);
    
    last_tick = Gpt_GetTimeElapsed();
}

/* ============================================================
 *  Local Functions
 * ============================================================ */
static uint32_t Map_ADC_To_PWM(uint16_t adc)
{
    uint32_t min_pwm = (65535 * 50) / 100; // 50%
    uint32_t max_pwm = (65535 * 80) / 100; // 80%
    if (adc <= PWM_DEAD_ADC) return 0;
    
    uint32_t duty = min_pwm + ((uint32_t)(adc - PWM_DEAD_ADC) * (max_pwm - min_pwm)) / (ADC_FULL_SCALE - PWM_DEAD_ADC);
    if(duty > max_pwm) duty = max_pwm;
    return duty;
}

static void Motor_Stop(void) {
    Pwm_SetDutyCycle(PWM_CH_ABS_L1A, 0); 
    Pwm_SetDutyCycle(PWM_CH_ABS_L1B, 0);
    Pwm_SetDutyCycle(PWM_CH_ABS_R1A, 0); 
    Pwm_SetDutyCycle(PWM_CH_ABS_R1B, 0);
    soft_start_duty = 0;
    motor_state = 0;
}

static void Motor_Forward(uint32_t duty) {
    Pwm_SetDutyCycle(PWM_CH_ABS_L1A, duty); 
    Pwm_SetDutyCycle(PWM_CH_ABS_L1B, 0);
    Pwm_SetDutyCycle(PWM_CH_ABS_R1A, duty); 
    Pwm_SetDutyCycle(PWM_CH_ABS_R1B, 0);
    motor_state = 1;
}

static void Motor_Reverse(uint32_t duty) {
    Pwm_SetDutyCycle(PWM_CH_ABS_L1A, 0); 
    Pwm_SetDutyCycle(PWM_CH_ABS_L1B, duty);
    Pwm_SetDutyCycle(PWM_CH_ABS_R1A, 0); 
    Pwm_SetDutyCycle(PWM_CH_ABS_R1B, duty);
    motor_state = 2;
}

/* ============================================================
 *  Main Cyclic Function
 * ============================================================ */
void App_Abs_MainFunction(void)
{
    uint16_t adc_val = 0;
    uint8_t brake_percent = 0;
    uint8_t dir = 0;
    uint32_t now = Gpt_GetTimeElapsed();
    
    // 1. Read Commands from RTE
    Rte_Read_AbsCtrl(&adc_val, &brake_percent, &dir);
    uint32_t rx_tick = Rte_Get_AbsRxTick();

    // 2. CAN Timeout Protection (recover when valid CAN frame resumes, unless motor stall fault)
    if (rx_tick == 0 || (now - rx_tick > CAN_RX_TIMEOUT_MS)) {
        Motor_Stop();
        motor_state = 4; // FAULT STATE
    } else if (motor_state == 4 && motor_no_response_cnt < MOTOR_NO_RESPONSE_LIMIT) {
        motor_state = 0; // Recover from CAN timeout fault
    }
    
    // 3. Encoder Speed Calculation (50ms Cycle)
    uint32_t dt_ms = now - last_tick;
    if (dt_ms >= 50U) {
        __disable_irq();
        uint32_t pulses_l = pulse_count_left;
        uint32_t pulses_r = pulse_count_right;
        pulse_count_left = 0U;
        pulse_count_right = 0U;
        __enable_irq();

        float dt_sec = (float)dt_ms / 1000.0f;
        float speed_l_mps = (((float)pulses_l / COUNTS_PER_WHEEL_REV) * WHEEL_CIRCUM_MM / 1000.0f) / dt_sec;
        float speed_r_mps = (((float)pulses_r / COUNTS_PER_WHEEL_REV) * WHEEL_CIRCUM_MM / 1000.0f) / dt_sec;
        
        uint32_t l_cmps = (uint32_t)(speed_l_mps * 100.0f);
        uint32_t r_cmps = (uint32_t)(speed_r_mps * 100.0f);
        
        wheel1_speed_cmps = (l_cmps > 255) ? 255 : (uint8_t)l_cmps;
        wheel2_speed_cmps = (r_cmps > 255) ? 255 : (uint8_t)r_cmps;
        
        // Soft start ramping
        if (soft_start_duty < 65535) {
            soft_start_duty += 1000; 
        }
        last_tick = now;
    }
    
    // 4. Motor No Response Monitor
    if (now - motor_monitor_last_tick >= 100) {
        motor_monitor_last_tick = now;
        if ((motor_state == 1 || motor_state == 2) && adc_val > 100) { 
            if (wheel1_speed_cmps <= 2 && wheel2_speed_cmps <= 2) {
                if (motor_no_response_cnt < 255) motor_no_response_cnt++;
                if (motor_no_response_cnt >= MOTOR_NO_RESPONSE_LIMIT) {
                    Motor_Stop();
                    motor_state = 4; // FAULT
                }
            } else {
                motor_no_response_cnt = 0;
            }
        } else {
            motor_no_response_cnt = 0;
        }
    }

    // 5. Motor Control Execution (Only if no fault)
    if (motor_state != 4) {
        if (Rte_Get_EmergencyState() != 0) {
            Motor_Stop();
            motor_state = 3;
        } 
        else if (brake_percent > 30) {
            // ABS Logic: pulse brake if speed > 10 cm/s
            uint32_t pwm_brake_left = (30 * 65535) / 100;
            uint32_t pwm_brake_right = (30 * 65535) / 100;
            
            if ((wheel1_speed_cmps + wheel2_speed_cmps) / 2 > 10) { 
                if (now % 100 < 50) { // 50Hz ABS stutter
                    pwm_brake_left = 0;
                    pwm_brake_right = 0;
                }
            }
            
            Pwm_SetDutyCycle(PWM_CH_ABS_L1A, pwm_brake_left); 
            Pwm_SetDutyCycle(PWM_CH_ABS_L1B, 0);
            Pwm_SetDutyCycle(PWM_CH_ABS_R1A, pwm_brake_right); 
            Pwm_SetDutyCycle(PWM_CH_ABS_R1B, 0);
            motor_state = 3; // BRAKE
            soft_start_duty = 0;
        } 
        else {
            uint32_t target_duty = Map_ADC_To_PWM(adc_val);
            uint32_t applied_duty = (target_duty < soft_start_duty) ? target_duty : soft_start_duty;
            
            if (target_duty == 0) {
                Motor_Stop();
            } else if (dir == 0) {
                Motor_Forward(applied_duty);
            } else {
                Motor_Reverse(applied_duty);
            }
        }
    }

    // 6. Transmit Feedback to Main (via RTE)
    if (now - last_log_tick >= 500) {
        Rte_Write_AbsSpeed(wheel1_speed_cmps, wheel2_speed_cmps, motor_state);
        last_log_tick = now;
    }
}
