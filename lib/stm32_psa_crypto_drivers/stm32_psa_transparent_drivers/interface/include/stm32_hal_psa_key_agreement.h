/**
  ******************************************************************************
  * @file    stm32_hal_psa_key_agreement.h
  * @brief   Header for stm32_hal_psa_key_agreement.c module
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

#ifndef STM32_HAL_PSA_KEY_AGREEMENT_H
#define STM32_HAL_PSA_KEY_AGREEMENT_H

#include "psa/crypto_types.h"

#ifdef STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED

#ifdef __cplusplus
extern "C" {
#endif

psa_status_t stm32_hal_transparent_key_agreement(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *peer_key,
  size_t peer_key_length,
  uint8_t *shared_secret,
  size_t shared_secret_size,
  size_t *shared_secret_length);

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED */
#endif /* STM32_HAL_PSA_KEY_AGREEMENT_H */
