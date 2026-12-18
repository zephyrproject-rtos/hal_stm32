/**
  ******************************************************************************
  * @file    stm32_hal_ecdsa.h
  * @brief   Header for stm32 hal ecdsa module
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
#ifndef STM32_HAL_ECDSA_H
#define STM32_HAL_ECDSA_H

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal_ec.h"
#include "stm32_hal_pka.h"
#include "stm32_hal_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ECDSA context referenced in PSA Crypto Drivers framework */
typedef struct stm32_hal_ecdsa_ctx_t
{
  stm32_hal_pka_ctx_t pka_ctx;
  STM32_HalEcParamTypeDef ecdsa_param;
} stm32_hal_ecdsa_ctx_t;

#ifdef STM32_HAL_ECDSA_DRIVER_ENABLED
STM32_HalStatusTypeDef STM32_HalEcdsaSignHash(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *p_key_buffer,
  const uint8_t *p_hash,
  size_t hash_length,
  uint8_t *p_signature,
  size_t signature_size,
  size_t *p_signature_length);

STM32_HalStatusTypeDef STM32_HalEcdsaVerifyHash(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *p_key_buffer,
  size_t key_buffer_size,
  const uint8_t *p_hash,
  size_t hash_length,
  const uint8_t *p_signature,
  size_t signature_length);

#endif /* STM32_HAL_ECDSA_DRIVER_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_ECDSA_H */
