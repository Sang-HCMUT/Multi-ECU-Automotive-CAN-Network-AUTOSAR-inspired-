#include "App_Eps.h"
#include "Rte.h"
#include "../../common/mcal/Gpt.h"
#include "../../common/mcal/Pwm.h"
#include <stdio.h>

static uint32_t last_can_tx_time = 0; // Last CAN tx time
static uint32_t last_log_time = 0;    // Last UART log time
static uint32_t last_active_time = 0; // Last active time
static uint8_t is_idle_mode = 0;      // Idle mode
static uint8_t prev_emergency_stop = 0;
static uint32_t last_duty = 1500;     // Last servo PWM pulse (us)
static uint16_t last_adc_values[2] = {0, 0}; // Last ADC values (Steering, Brake)
static const uint16_t ADC_NOISE_THRESHOLD = 20; // ADC noise threshold
static const uint32_t IDLE_TIMEOUT_MS = 3000; // Idle timeout (3s)

// Mapping values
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
    // Start PWM via MCAL (Servo control)
    Pwm_Init(PWM_CH_EPS_SERVO);
}

void App_Eps_MainFunction(void)
{
    uint32_t now = Gpt_GetTimeElapsed();
    uint16_t steering_raw = Rte_Get_SteeringRaw();
    uint16_t brake_raw = Rte_Get_BrakeRaw();

    /* Check for ADC changes to determine activity (Check Steering and Brake) */
    uint8_t activity_detected = 0; // Activity state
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
        last_active_time = now; // Update active time
        if (is_idle_mode && !eps_emergency_stop) {
            is_idle_mode = 0; // Switch to active state
            Pwm_Init(PWM_CH_EPS_SERVO);
            Pwm_SetDutyCycle(PWM_CH_EPS_SERVO, last_duty);
            printf("WAKE UP - Exit Idle Mode\r\n");
        }
    } else { 
        if (!is_idle_mode && (now - last_active_time > IDLE_TIMEOUT_MS)) { 
            is_idle_mode = 1; // Switch to idle state
            Pwm_DeInit(PWM_CH_EPS_SERVO); // Stop Servo power via MCAL
            printf("ENTER SLEEP MODE - Servo PWM Stopped\r\n");
        }
    }

    // EPS Processing (Local steering assistance): Servo control with smoothing (EMA & Slew Rate) 
    static uint32_t last_eps_update = 0;
    if (!is_idle_mode && !eps_emergency_stop && (now - last_eps_update >= 20)) {
        last_eps_update = now;
        
        // Smooth ADC using EMA filter (Exponential Moving Average)
        static float smoothed_adc = 2048.0f;
        smoothed_adc = (0.15f * steering_raw) + (0.85f * smoothed_adc);
        
        // Map to PWM pulse (1000us -> 2000us)
        uint32_t target_duty = (uint32_t)map((uint16_t)smoothed_adc, 0, 4095, 1000, 2000);
        
        // Hysteresis combined with Slew Rate algorithm (Absolute vibration/noise reduction)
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

    // Transmit CAN Bus: Send data periodically (50ms when active, 500ms when idle) 
    uint32_t tx_interval = is_idle_mode ? 500 : 50;
    if (now - last_can_tx_time >= tx_interval)
    {
      last_can_tx_time = now;

      // Đọc giá trị thực tế từ các chân ADC
      uint16_t throttle_raw = Rte_Get_ThrottleRaw();
      
      // Chuyển đổi giá trị ADC (0-4095) sang các dải phân giải phù hợp cho CAN
      uint16_t throttle_adc = throttle_raw;
      uint8_t throttle_percent = (uint8_t)map(throttle_raw, 0, 4095, 0, 100);
      uint8_t brake_percent = (uint8_t)map(brake_raw, 0, 4095, 0, 100);
      uint8_t steering_can = (uint8_t)map(steering_raw, 0, 4095, 0, 255);

      // Nếu có tín hiệu phanh khẩn cấp từ Airbag, cưỡng ép ngắt Ga và phanh tối đa
      if (eps_emergency_stop) {
          throttle_percent = 0;
          throttle_adc = 0;
          brake_percent = 100;
      }

      // Throttle UART log to 500ms to avoid blocking the 10ms SchM cycle
      if (!is_idle_mode && (now - last_log_time >= 500U)) {
          last_log_time = now;
          printf("ADC: Volang=%u, Ga=%u, Phanh=%u | TX_CAN: Ga=%u%%, Phanh=%u%%, Volang_CAN=%u\r\n", 
                 steering_raw, throttle_raw, brake_raw, throttle_percent, brake_percent, steering_can);
      }

      // Gửi tín hiệu điều khiển thật xuống ABS thông qua RTE -> Com (dir = 0: Forward)
      Rte_Write_AbsCtrl(throttle_adc, brake_percent, 0);
    }
}
