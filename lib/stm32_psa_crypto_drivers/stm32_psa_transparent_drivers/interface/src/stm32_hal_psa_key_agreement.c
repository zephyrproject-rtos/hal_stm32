/**
   ******************************************************************************
   * @file    stm32_hal_psa_key_agreement.c
   * @brief   Key Agreement implementation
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

#include "psa/crypto.h"

#include "stm32_hal_ecdh.h"
#include "stm32_hal_psa_key_agreement.h"
#include "stm32_hal_psa_translator.h"

#ifdef STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED

psa_status_t stm32_hal_transparent_key_agreement(
  const psa_key_attributes_t *attributes,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  psa_algorithm_t alg,
  const uint8_t *peer_key,
  size_t peer_key_length,
  uint8_t *shared_secret,
  size_t shared_secret_size,
  size_t *shared_secret_length)
{
  STM32_HalEcIdTypeDef curve_id = STM32_HAL_EC_CURVE_COUNT;
  psa_key_type_t key_type = psa_get_key_type(attributes);
  STM32_HalStatusTypeDef hal_status;
  psa_status_t status;

  if (PSA_KEY_TYPE_IS_ECC(key_type))
  {
    if (!PSA_ALG_IS_ECDH(alg))
    {
      return PSA_ERROR_NOT_SUPPORTED;
    }

    status = psa_to_stm32_hal_curve_id(attributes, &curve_id);
    if (status != PSA_SUCCESS)
    {
      return status;
    }
  }

  hal_status = STM32_HalEcdh(curve_id, key_buffer, key_buffer_size, peer_key, peer_key_length,
                             shared_secret, shared_secret_size, shared_secret_length);

  return STM32_HalStatusToPsaStatus_helper(hal_status);
}

#endif /* STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED */
