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
#include "stm32g4xx_ll_lpuart.h"
#include "stm32g4xx_ll_rcc.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_crs.h"
#include "stm32g4xx_ll_system.h"
#include "stm32g4xx_ll_exti.h"
#include "stm32g4xx_ll_cortex.h"
#include "stm32g4xx_ll_utils.h"
#include "stm32g4xx_ll_pwr.h"
#include "stm32g4xx_ll_dma.h"
#include "stm32g4xx_ll_tim.h"
#include "stm32g4xx_ll_usart.h"
#include "stm32g4xx_ll_gpio.h"

#if defined(USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif /* USE_FULL_ASSERT */

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdint.h>
#include <stdbool.h>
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
void main_loop (void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define USER_BUTTON_Pin LL_GPIO_PIN_13
#define USER_BUTTON_GPIO_Port GPIOC
#define USER_BUTTON_EXTI_IRQn EXTI15_10_IRQn
#define GRN_LED_Pin LL_GPIO_PIN_5
#define GRN_LED_GPIO_Port GPIOA
#ifndef NVIC_PRIORITYGROUP_0
#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,
                                                                 4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,
                                                                 3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,
                                                                 2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,
                                                                 1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,
                                                                 0 bit  for subpriority */
#endif

/* USER CODE BEGIN Private defines */
/*****************************************************************************
 *****************************************************************************
 *    U S E R    C O N F I G U R A T I O N    S T A R T
 *****************************************************************************
 *****************************************************************************/

/* Set to 1 to use timer tasks.
 * Set to 0 to use manual timerStamp/timerElapsed routines. */
#define TIMER_TYPE_TASK 0
  #if (1 == TIMER_TYPE_TASK)
    /* Maximum number of tasks that can be created.
     * Adjust to accommodate RAM resources and project design. */
    #define MAX_TIMER_TASKS (20u)
  #else
    #define MAX_TIMER_TASKS (0)
  #endif

/* Set to 1 for user interaction via a UART terminal.
 * Set to 0 if no user interaction via a UART terminal. */
#define TERMINAL_ENABLE 1
  #if (1 == TERMINAL_ENABLE)
    /* Uncomment one of the following to set the UART peripheral. */
    #define CMD_UART 1 /* LPUART1 (ST-Link Virtual COM Port) */
    //#define CMD_UART 2 /* USART1 (Arduino TX/RX pins) */

    /* Set to 1 to demonstrate how single precision floating point values can
     *   be input via the terminal.
     *   See readme.md for stdio.h float support if STDIO_ENABLE = 1
     * Set to 0 to disable float test function */
    #define PRINT_FLOAT_ENABLE 1

    /* Set to 1 to demonstrate recursion and stack overflow via the terminal.
     *   NOT RECOMMENDED!  FOR EDUCATIONAL PURPOSE ONLY
     * Set to 0 to disable recur test function */
    #define RECURSION_ENABLE 1

    /* Set to 1 to use stdio.h standard C library
     * Set to 0 to use iofunc.c routines that do not rely on stdio.h */
    #define STDIO_ENABLE 0
  #else
    /* Minimize code size */
    #define CMD_UART 0
    #define PRINT_FLOAT_ENABLE 0
    #define RECURSION_ENABLE 0
    #define STDIO_ENABLE 0
  #endif

/*****************************************************************************
 *****************************************************************************
 *    U S E R    C O N F I G U R A T I O N    E N D
 *****************************************************************************
 *****************************************************************************/
/* Validate user configuration */
#if (TIMER_TYPE_TASK > 1)
#error Invalid user TIMER_TYPE_TASK definition
#endif
#if (TERMINAL_ENABLE > 1)
#error Invalid user TERMINAL_ENABLE definition
#endif
#if (CMD_UART > 2)
#error Invalid user CMD_UART definition
#endif
#if (STDIO_ENABLE > 1)
#error Invalid user STDIO_ENABLE definition
#endif
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
