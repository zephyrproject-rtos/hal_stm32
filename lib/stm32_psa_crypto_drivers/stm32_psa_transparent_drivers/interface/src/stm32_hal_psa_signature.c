/**
  ******************************************************************************
  * @file    stm32_hal_psa_signature.c
  * @brief   Implementation of STM32 signature driver interface module to PSA API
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

/* Includes ------------------------------------------------------------------*/
#include "psa/crypto.h"

#include "stm32_hal_psa_signature.h"
#include "stm32_hal_psa_translator.h"

#include <stdio.h>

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
  size_t *signature_length)
{
  psa_status_t status = PSA_ERROR_HARDWARE_FAILURE;

  if (PSA_ALG_IS_SIGN_HASH(alg))
  {
    size_t hash_length = 0;
    uint8_t hash[PSA_HASH_MAX_SIZE];

    status = psa_hash_compute(PSA_ALG_SIGN_GET_HASH(alg), input, input_length,
                              hash, sizeof(hash), &hash_length);
    if (status != PSA_SUCCESS)
    {
      return status;
    }

    return stm32_hal_transparent_signature_sign_hash(attributes, key_buffer, key_buffer_size,
                                                     alg, hash, hash_length, signature,
                                                     signature_size, signature_length);
  }

  return PSA_ERROR_INVALID_ARGUMENT;
}

psa_status_t stm32_hal_transparent_signature_verify_message(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *input,
  size_t input_length,
  const uint8_t *signature,
  size_t signature_length)
{
  psa_status_t status = PSA_ERROR_HARDWARE_FAILURE;

  if (PSA_ALG_IS_SIGN_HASH(alg))
  {
    size_t hash_length = 0;
    uint8_t hash[PSA_HASH_MAX_SIZE];

    status = psa_hash_compute(PSA_ALG_SIGN_GET_HASH(alg), input, input_length,
                              hash, sizeof(hash), &hash_length);
    if (status != PSA_SUCCESS)
    {
      return status;
    }

    return stm32_hal_transparent_signature_verify_hash(attributes, key_buffer, key_buffer_size,
                                                       alg, hash, hash_length, signature, signature_length);
  }

  return PSA_ERROR_INVALID_ARGUMENT;
}

psa_status_t stm32_hal_transparent_signature_sign_hash(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *hash,
  size_t hash_length,
  uint8_t *signature,
  size_t signature_size,
  size_t *signature_length)
{
#if defined(PSA_WANT_ALG_ECDSA)
  STM32_HalEcIdTypeDef curve_id = STM32_HAL_EC_CURVE_COUNT;
  psa_key_type_t key_type = psa_get_key_type(attributes);
  STM32_HalStatusTypeDef hal_status;
  psa_status_t status;

  if (PSA_KEY_TYPE_IS_ECC(key_type))
  {
    if (PSA_ALG_ECDSA_IS_DETERMINISTIC(alg))
    {
      return PSA_ERROR_NOT_SUPPORTED;
    }

    status = psa_to_stm32_hal_curve_id(attributes, &curve_id);
    if (status != PSA_SUCCESS)
    {
      return status;
    }

    hal_status = STM32_HalEcdsaSignHash(curve_id, key_buffer, hash, hash_length, signature,
                                        signature_size, signature_length);
    return STM32_HalStatusToPsaStatus_helper(hal_status);
  }
#else
  (void)attributes;
  (void)key_buffer;
  (void)key_buffer_size;
  (void)alg;
  (void)hash;
  (void)hash_length;
  (void)signature;
  (void)signature_size;
  (void)signature_length;
#endif /* PSA_WANT_ALG_ECDSA */

  return PSA_ERROR_NOT_SUPPORTED;
}

psa_status_t stm32_hal_transparent_signature_verify_hash(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *hash,
  size_t hash_length,
  const uint8_t *signature,
  size_t signature_length)
{
#if defined(PSA_WANT_ALG_ECDSA)
  STM32_HalEcIdTypeDef curve_id = STM32_HAL_EC_CURVE_COUNT;
  psa_key_type_t key_type = psa_get_key_type(attributes);
  STM32_HalStatusTypeDef hal_status;
  psa_status_t status;

  if (PSA_KEY_TYPE_IS_ECC(key_type))
  {
    if (PSA_ALG_ECDSA_IS_DETERMINISTIC(alg))
    {
      return PSA_ERROR_NOT_SUPPORTED;
    }

    status = psa_to_stm32_hal_curve_id(attributes, &curve_id);
    if (status != PSA_SUCCESS)
    {
      return status;
    }

    hal_status = STM32_HalEcdsaVerifyHash(curve_id, key_buffer, key_buffer_size,
                                          hash, hash_length,
                                          signature, signature_length);
    return STM32_HalStatusToPsaStatus_helper(hal_status);
  }
#else
  (void)attributes;
  (void)key_buffer;
  (void)key_buffer_size;
  (void)alg;
  (void)hash;
  (void)hash_length;
  (void)signature;
  (void)signature_length;
#endif /* PSA_WANT_ALG_ECDSA */

  return PSA_ERROR_NOT_SUPPORTED;
}

#endif /* STM32_HAL_PSA_SIGNATURE_DRIVER_ENABLED */
