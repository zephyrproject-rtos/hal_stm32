/**
  ******************************************************************************
  * @file    stm32_hal_ec.h
  * @brief   Header for stm32 hal ec module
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef STM32_HAL_EC_H
#define STM32_HAL_EC_H

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal_core_config.h"
#include "stm32_hal_types.h"
#include "stm32_soc_hal.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * STM32_PKA_HAL_V* helper macros to differenciate between the several HAL
 * API versions for the PKA device among STM32 SoCs.
 */
#if defined(HAL_VERSION_MAIN) && (HAL_VERSION_MAIN == 2)
#define STM32_PKA_HAL_V2
#else
#define STM32_PKA_HAL_V1
#endif

typedef struct
{
  uint32_t prime_order_size;     /*!< Number of bytes in prime order */
  uint32_t modulus_size;         /*!< Number of bytes in prime modulus */
  uint32_t a_sign;               /*!< Sign of A coef (0 = positive, 1 = negative) */
  const uint8_t *a_abs;          /*!< abs(A) coef */
  const uint8_t *b;              /*!< B coef */
  const uint8_t *modulus;        /*!< curve modulus value p */
  const uint8_t *pointx;         /*!< Gx basepoint */
  const uint8_t *pointy;         /*!< Gy basepoint */
  const uint8_t *prime_order;    /*!< order of the curve n */
} STM32_HalEcParamTypeDef;

typedef enum
{
  STM32_HAL_EC_CURVE_P256R1 = 0U,
  STM32_HAL_EC_CURVE_P384R1 = 1U,
  STM32_HAL_EC_CURVE_P521R1 = 2U,
  STM32_HAL_EC_CURVE_P256K1 = 3U,
  STM32_HAL_EC_CURVE_BRAINPOOL_P256R1 = 4U,
  STM32_HAL_EC_CURVE_BRAINPOOL_P384R1 = 5U,
  STM32_HAL_EC_CURVE_BRAINPOOL_P512R1 = 6U,
  STM32_HAL_EC_CURVE_COUNT
} STM32_HalEcIdTypeDef;

#if defined(STM32_HAL_EC_DRIVER_ENABLED)

const STM32_HalEcParamTypeDef *STM32_HalEcGetCurveParam(STM32_HalEcIdTypeDef curve_id);

#endif /* STM32_HAL_EC_DRIVER_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_EC_H */
