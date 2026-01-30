/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f3xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DAC_SPS 1000000
#define APB1_TIMER_CLOCK 72000000
#define MAIN_CLOCK 72000000
#define ADC_SPS 4000000
#define AN_NORTH_Pin GPIO_PIN_0
#define AN_NORTH_GPIO_Port GPIOA
#define PHASE_SOUTH_Pin GPIO_PIN_2
#define PHASE_SOUTH_GPIO_Port GPIOA
#define AN_TX_OUT_Pin GPIO_PIN_5
#define AN_TX_OUT_GPIO_Port GPIOA
#define PHASE_EAST_Pin GPIO_PIN_6
#define PHASE_EAST_GPIO_Port GPIOA
#define AN_SOUTH_Pin GPIO_PIN_4
#define AN_SOUTH_GPIO_Port GPIOC
#define AN_EAST_Pin GPIO_PIN_13
#define AN_EAST_GPIO_Port GPIOB
#define AN_WEST_Pin GPIO_PIN_15
#define AN_WEST_GPIO_Port GPIOB
#define PHASE_WEST_Pin GPIO_PIN_6
#define PHASE_WEST_GPIO_Port GPIOC
#define PHASE_NORTH_Pin GPIO_PIN_8
#define PHASE_NORTH_GPIO_Port GPIOA
#define EAST_WEST_SCL_Pin GPIO_PIN_9
#define EAST_WEST_SCL_GPIO_Port GPIOA
#define EAST_WEST_SDA_Pin GPIO_PIN_10
#define EAST_WEST_SDA_GPIO_Port GPIOA
#define USB_DM_Pin GPIO_PIN_11
#define USB_DM_GPIO_Port GPIOA
#define USB_DP_Pin GPIO_PIN_12
#define USB_DP_GPIO_Port GPIOA
#define JTMS_SWDIO_Pin GPIO_PIN_13
#define JTMS_SWDIO_GPIO_Port GPIOA
#define JTCK_SWCLK_Pin GPIO_PIN_14
#define JTCK_SWCLK_GPIO_Port GPIOA
#define LORA_SS_Pin GPIO_PIN_15
#define LORA_SS_GPIO_Port GPIOA
#define LORA_SCK_Pin GPIO_PIN_10
#define LORA_SCK_GPIO_Port GPIOC
#define LORA_MISO_Pin GPIO_PIN_11
#define LORA_MISO_GPIO_Port GPIOC
#define LORA_MOSI_Pin GPIO_PIN_12
#define LORA_MOSI_GPIO_Port GPIOC
#define LORA_IRQ_Pin GPIO_PIN_2
#define LORA_IRQ_GPIO_Port GPIOD
#define LORA_IRQ_EXTI_IRQn EXTI2_TSC_IRQn
#define JTDO_TRACESWO_Pin GPIO_PIN_3
#define JTDO_TRACESWO_GPIO_Port GPIOB
#define NORTH_SOUTH_SCL_Pin GPIO_PIN_6
#define NORTH_SOUTH_SCL_GPIO_Port GPIOB
#define NORTH_SOUTH_SDA_Pin GPIO_PIN_7
#define NORTH_SOUTH_SDA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
