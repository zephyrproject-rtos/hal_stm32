/**
  ******************************************************************************
  * @file    stm32_hal_psa_signature.h
  * @brief   Header for stm32_hal_psa_signature.c module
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
#ifndef STM32_HAL_PSA_SIGNATURE_H
#define STM32_HAL_PSA_SIGNATURE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "psa/crypto_types.h"

#include "stm32_hal_ecdsa.h"
#include "stm32_hal_types.h"
#include "stm32_hal_psa_translator.h"

#if defined(STM32_HAL_PSA_SIGNATURE_DRIVER_ENABLED)

psa_status_t stm32_hal_transparent_signature_sign_message(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *input,
  size_t input_length,
  uint8_t *signature,
  size_t signature_size,
  size_t *signature_length);

psa_status_t stm32_hal_transparent_signature_verify_message(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *input,
  size_t input_length,
  const uint8_t *signature,
  size_t signature_length);

psa_status_t stm32_hal_transparent_signature_sign_hash(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *hash,
  size_t hash_length,
  uint8_t *signature,
  size_t signature_size,
  size_t *signature_length);

psa_status_t stm32_hal_transparent_signature_verify_hash(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *hash,
  size_t hash_length,
  const uint8_t *signature,
  size_t signature_length);

#endif /* STM32_HAL_PSA_SIGNATURE_DRIVER_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_PSA_SIGNATURE_H */
