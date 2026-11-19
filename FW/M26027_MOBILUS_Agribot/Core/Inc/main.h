/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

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
#define EXT_RCV_6_Pin GPIO_PIN_13
#define EXT_RCV_6_GPIO_Port GPIOC
#define EXT_RCV_6_EXTI_IRQn EXTI15_10_IRQn
#define DIO_SP_1_Pin GPIO_PIN_0
#define DIO_SP_1_GPIO_Port GPIOC
#define DIO_SP_2_Pin GPIO_PIN_1
#define DIO_SP_2_GPIO_Port GPIOC
#define DIO_SP_3_Pin GPIO_PIN_2
#define DIO_SP_3_GPIO_Port GPIOC
#define DIO_SP_4_Pin GPIO_PIN_3
#define DIO_SP_4_GPIO_Port GPIOC
#define DI_SENS1_1_Pin GPIO_PIN_0
#define DI_SENS1_1_GPIO_Port GPIOA
#define DI_SENS1_2_Pin GPIO_PIN_1
#define DI_SENS1_2_GPIO_Port GPIOA
#define DI_SENS2_1_Pin GPIO_PIN_2
#define DI_SENS2_1_GPIO_Port GPIOA
#define DI_SENS2_2_Pin GPIO_PIN_3
#define DI_SENS2_2_GPIO_Port GPIOA
#define DI_SENS3_1_Pin GPIO_PIN_4
#define DI_SENS3_1_GPIO_Port GPIOA
#define DI_SENS3_2_Pin GPIO_PIN_5
#define DI_SENS3_2_GPIO_Port GPIOA
#define DI_SENS4_1_Pin GPIO_PIN_6
#define DI_SENS4_1_GPIO_Port GPIOA
#define DI_SENS4_2_Pin GPIO_PIN_7
#define DI_SENS4_2_GPIO_Port GPIOA
#define DIO_SP_5_Pin GPIO_PIN_4
#define DIO_SP_5_GPIO_Port GPIOC
#define DIO_SP_6_Pin GPIO_PIN_5
#define DIO_SP_6_GPIO_Port GPIOC
#define SPI2_CS_Pin GPIO_PIN_7
#define SPI2_CS_GPIO_Port GPIOE
#define DI_PT_1_Pin GPIO_PIN_8
#define DI_PT_1_GPIO_Port GPIOE
#define DI_PT_2_Pin GPIO_PIN_9
#define DI_PT_2_GPIO_Port GPIOE
#define DI_PT_3_Pin GPIO_PIN_10
#define DI_PT_3_GPIO_Port GPIOE
#define DI_PT_4_Pin GPIO_PIN_11
#define DI_PT_4_GPIO_Port GPIOE
#define DI_PT_5_Pin GPIO_PIN_12
#define DI_PT_5_GPIO_Port GPIOE
#define DI_PT_6_Pin GPIO_PIN_13
#define DI_PT_6_GPIO_Port GPIOE
#define DI_PT_7_Pin GPIO_PIN_14
#define DI_PT_7_GPIO_Port GPIOE
#define DI_PT_8_Pin GPIO_PIN_15
#define DI_PT_8_GPIO_Port GPIOE
#define PB12_USART3_EN_Pin GPIO_PIN_12
#define PB12_USART3_EN_GPIO_Port GPIOB
#define DO_RO_1_Pin GPIO_PIN_8
#define DO_RO_1_GPIO_Port GPIOD
#define DO_RO_2_Pin GPIO_PIN_9
#define DO_RO_2_GPIO_Port GPIOD
#define DO_RO_3_Pin GPIO_PIN_10
#define DO_RO_3_GPIO_Port GPIOD
#define DO_RO_4_Pin GPIO_PIN_11
#define DO_RO_4_GPIO_Port GPIOD
#define DO_RO_5_Pin GPIO_PIN_12
#define DO_RO_5_GPIO_Port GPIOD
#define DO_RO_6_Pin GPIO_PIN_13
#define DO_RO_6_GPIO_Port GPIOD
#define DO_RO_7_Pin GPIO_PIN_14
#define DO_RO_7_GPIO_Port GPIOD
#define DO_RO_8_Pin GPIO_PIN_15
#define DO_RO_8_GPIO_Port GPIOD
#define EXT_RCV_1_Pin GPIO_PIN_8
#define EXT_RCV_1_GPIO_Port GPIOC
#define EXT_RCV_1_EXTI_IRQn EXTI9_5_IRQn
#define EXT_RCV_2_Pin GPIO_PIN_9
#define EXT_RCV_2_GPIO_Port GPIOC
#define EXT_RCV_2_EXTI_IRQn EXTI9_5_IRQn
#define EXT_RCV_3_Pin GPIO_PIN_10
#define EXT_RCV_3_GPIO_Port GPIOC
#define EXT_RCV_3_EXTI_IRQn EXTI15_10_IRQn
#define EXT_RCV_4_Pin GPIO_PIN_11
#define EXT_RCV_4_GPIO_Port GPIOC
#define EXT_RCV_4_EXTI_IRQn EXTI15_10_IRQn
#define EXT_RCV_5_Pin GPIO_PIN_12
#define EXT_RCV_5_GPIO_Port GPIOC
#define EXT_RCV_5_EXTI_IRQn EXTI15_10_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
