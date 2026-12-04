/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "can.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

#include "stm32f1xx_hal.h"
#include "../../flash_if.h"
#include "../../crc32.h"

#define BOOTLOADER_WAIT_TIME_MS 2000U
#define FOTA_RX_TIMEOUT_MS      5000U
#define MAX_APP_SIZE_BYTES      (46U * 1024U)

#define CAN_ID_FOTA_HEADER      0x400U
#define CAN_ID_FOTA_DATA        0x401U
#define CAN_ID_FOTA_ACK         0x403U

#define FOTA_ACK_READY          0x01U
#define FOTA_ACK_CHUNK_OK       0x02U
#define FOTA_ACK_DONE_OK        0x03U
#define FOTA_ERR_SIZE           0xE1U
#define FOTA_ERR_TIMEOUT        0xE2U
#define FOTA_ERR_FLASH          0xE3U
#define FOTA_ERR_CRC            0xEEU

typedef void (*pFunction)(void);

static void Boot_SendAck(uint8_t node_id, uint8_t status) {
    CAN_TxHeaderTypeDef txHeader = {0};
    uint8_t txData[2] = { node_id, status };
    uint32_t txMailbox = 0;

    txHeader.StdId = CAN_ID_FOTA_ACK;
    txHeader.IDE = CAN_ID_STD;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.DLC = 2;

    uint32_t wait_start = HAL_GetTick();
    while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U) {
        if ((HAL_GetTick() - wait_start) > 50U) {
            return;
        }
    }
    HAL_CAN_AddTxMessage(&hcan, &txHeader, txData, &txMailbox);
}

void JumpToApplication(void) {
    uint32_t JumpAddress;
    pFunction Jump_To_App;

    if (((*(__IO uint32_t*)APP_START_ADDRESS) & 0x2FFE0000 ) == 0x20000000) {
        HAL_CAN_DeInit(&hcan);
        HAL_DeInit();
        __disable_irq();

        JumpAddress = *(__IO uint32_t*) (APP_START_ADDRESS + 4);
        Jump_To_App = (pFunction) JumpAddress;
        __set_MSP(*(__IO uint32_t*) APP_START_ADDRESS);
        Jump_To_App();
    }
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CAN_Init();

  Flash_Init();

  printf("\r\n=================================\r\n");
  printf("BOOTLOADER STARTED\r\n");
  printf("=================================\r\n");

  BootMetadata_t metadata;
  Flash_ReadMetadata(&metadata);
  if (metadata.NodeId == 0xFFFFFFFFU) {
      metadata.NodeId = 0U;
  }
  if (metadata.AppValidFlag == 0xFFFFFFFFU) {
      metadata.AppValidFlag = 0U;
  }
  
  printf("[INFO] Metadata - Valid: %lu, NodeId: %lu, Size: %lu, CRC: 0x%08lX\r\n", 
         metadata.AppValidFlag, metadata.NodeId, metadata.FirmwareSize, metadata.FirmwareCRC32);

  uint8_t enter_fota = 0;
  uint8_t target_node_id = 0;
  uint32_t start_tick = HAL_GetTick();

  CAN_FilterTypeDef sFilterConfig;
  sFilterConfig.FilterBank = 0;
  sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
  sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
  sFilterConfig.FilterIdHigh = 0x0000;
  sFilterConfig.FilterIdLow = 0x0000;
  sFilterConfig.FilterMaskIdHigh = 0x0000;
  sFilterConfig.FilterMaskIdLow = 0x0000;
  sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
  sFilterConfig.FilterActivation = ENABLE;
  sFilterConfig.SlaveStartFilterBank = 14;
  HAL_CAN_ConfigFilter(&hcan, &sFilterConfig);
  HAL_CAN_Start(&hcan);

  printf("[INFO] Waiting %lu ms for FOTA request (CAN ID 0x400)...\r\n", (unsigned long)BOOTLOADER_WAIT_TIME_MS);

  while((HAL_GetTick() - start_tick) < BOOTLOADER_WAIT_TIME_MS) {
      if (HAL_CAN_GetRxFifoFillLevel(&hcan, CAN_RX_FIFO0) > 0) {
          CAN_RxHeaderTypeDef RxHeader;
          uint8_t RxData[8];
          HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &RxHeader, RxData);

          if (RxHeader.IDE == CAN_ID_STD && RxHeader.StdId == CAN_ID_FOTA_HEADER && RxHeader.DLC == 8) {
              uint32_t fw_size = ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | RxData[0];
              uint8_t req_node_id = RxData[3];
              uint32_t fw_crc = ((uint32_t)RxData[7] << 24) | ((uint32_t)RxData[6] << 16) |
                                ((uint32_t)RxData[5] << 8) | RxData[4];

              /* Ignore request meant for a different ECU node */
              if (metadata.NodeId >= 1U && metadata.NodeId <= 3U && req_node_id != (uint8_t)metadata.NodeId) {
                  continue;
              }

              if (fw_size == 0U || fw_size > MAX_APP_SIZE_BYTES) {
                  printf("[FOTA] Invalid firmware size: %lu\r\n", fw_size);
                  Boot_SendAck(req_node_id, FOTA_ERR_SIZE);
                  continue;
              }

              target_node_id = req_node_id;
              metadata.FirmwareSize = fw_size;
              metadata.FirmwareCRC32 = fw_crc;
              metadata.NodeId = req_node_id;
              metadata.AppValidFlag = 0U; 
              
              printf("[FOTA] Node %u FOTA Start. Size: %lu bytes, CRC: 0x%08lX\r\n", 
                     target_node_id, metadata.FirmwareSize, metadata.FirmwareCRC32);
              
              Flash_WriteMetadata(&metadata); 
              if (!Flash_EraseAppRegion()) {
                  printf("[FOTA] Erase failed!\r\n");
                  Boot_SendAck(target_node_id, FOTA_ERR_FLASH);
                  break;
              }
              printf("[FOTA] Erase complete. Sending READY ACK...\r\n");
              Boot_SendAck(target_node_id, FOTA_ACK_READY);
              
              enter_fota = 1;
              break; 
          }
      }
  }

  if (enter_fota) {
      uint32_t current_write_address = APP_START_ADDRESS;
      uint32_t bytes_written = 0;
      uint32_t last_rx_tick = HAL_GetTick();
      uint8_t fota_error = 0;

      while(bytes_written < metadata.FirmwareSize) {
          if ((HAL_GetTick() - last_rx_tick) > FOTA_RX_TIMEOUT_MS) {
              printf("[FOTA] RX Timeout!\r\n");
              Boot_SendAck(target_node_id, FOTA_ERR_TIMEOUT);
              fota_error = 1;
              break;
          }

          if (HAL_CAN_GetRxFifoFillLevel(&hcan, CAN_RX_FIFO0) > 0) {
              CAN_RxHeaderTypeDef RxHeader;
              uint8_t RxData[8];
              HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &RxHeader, RxData);

              if (RxHeader.IDE == CAN_ID_STD && RxHeader.StdId == CAN_ID_FOTA_DATA) {
                  uint32_t remaining = metadata.FirmwareSize - bytes_written;
                  uint32_t chunk_size = (remaining > 8U) ? 8U : remaining;
                  if (!Flash_WriteData(current_write_address, RxData, chunk_size)) {
                      printf("[FOTA] Flash write failed at 0x%08lX!\r\n", current_write_address);
                      Boot_SendAck(target_node_id, FOTA_ERR_FLASH);
                      fota_error = 1;
                      break;
                  }
                  current_write_address += chunk_size;
                  bytes_written += chunk_size;
                  last_rx_tick = HAL_GetTick();
                  Boot_SendAck(target_node_id, FOTA_ACK_CHUNK_OK);
              }
          }
      }

      if (!fota_error) {
          printf("[FOTA] Download complete (%lu bytes).\r\n", bytes_written);
          
          uint32_t calculated_crc = CRC32_Calculate((const uint8_t*)APP_START_ADDRESS, metadata.FirmwareSize);
          printf("[FOTA] Calculated CRC: 0x%08lX, Expected: 0x%08lX\r\n", calculated_crc, metadata.FirmwareCRC32);
          
          if (calculated_crc == metadata.FirmwareCRC32) {
              printf("[FOTA] CRC Match! Marking app as Valid.\r\n");
              metadata.AppValidFlag = 1U;
              Flash_WriteMetadata(&metadata);
              Boot_SendAck(target_node_id, FOTA_ACK_DONE_OK);
          } else {
              printf("[FOTA] CRC Mismatch! Marking app as Invalid.\r\n");
              metadata.AppValidFlag = 0U;
              Flash_WriteMetadata(&metadata);
              Boot_SendAck(target_node_id, FOTA_ERR_CRC);
          }
      }

      HAL_Delay(20);
      printf("[FOTA] Resetting system...\r\n");
      NVIC_SystemReset();
  } else {
      printf("[INFO] No FOTA request received.\r\n");
  }

  if (metadata.AppValidFlag == 1) {
      printf("[INFO] App is valid. Jumping to Application...\r\n");
      JumpToApplication();
  } else {
      printf("[ERROR] App is INVALID! Staying in Bootloader...\r\n");
  }

  while (1) {
      HAL_Delay(100);
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
int __io_putchar(int ch)
{
  extern UART_HandleTypeDef huart1;
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
