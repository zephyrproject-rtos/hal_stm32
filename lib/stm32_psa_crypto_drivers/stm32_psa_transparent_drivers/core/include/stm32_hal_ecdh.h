/**
  ******************************************************************************
  * @file    stm32_hal_ecdh.h
  * @brief   Header for stm32_hal_ecdh.c module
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

#ifndef STM32_HAL_ECDH_H
#define STM32_HAL_ECDH_H

#include "stm32_hal_ec.h"
#include "stm32_hal_pka.h"
#include "stm32_hal_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ECDH context referenced in PSA Crypto Drivers framework */
typedef struct stm32_hal_ecdh_ctx_t
{
  stm32_hal_pka_ctx_t pka_ctx;
} stm32_hal_ecdh_ctx_t;

#ifdef STM32_HAL_ECDH_DRIVER_ENABLED
STM32_HalStatusTypeDef STM32_HalEcdh(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  const uint8_t *peer_key,
  size_t peer_key_length,
  uint8_t *shared_secret,
  size_t shared_secret_size,
  size_t *shared_secret_length);
#endif /* STM32_HAL_ECDH_DRIVER_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_ECDH_H */
