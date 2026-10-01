/**
  ******************************************************************************
  * @file    stm32_hal_psa_translator.c
  * @brief   Implementation of STM32 translator driver interface module to PSA API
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
#include "stm32_hal_psa_translator.h"
#include "stm32_hal_types.h"

#include "psa/crypto.h"

psa_status_t STM32_HalStatusToPsaStatus_helper(STM32_HalStatusTypeDef hal_status)
{
  switch (hal_status)
  {
    case STM32_HAL_SUCCESS:
      return PSA_SUCCESS;

    case STM32_HAL_ERROR_NOT_SUPPORTED:
      return PSA_ERROR_NOT_SUPPORTED;

    case STM32_HAL_WRONG_KEY_TYPE:
      return PSA_ERROR_INVALID_ARGUMENT;

    case STM32_HAL_STORAGE_ERROR:
      return PSA_ERROR_STORAGE_FAILURE;

    case STM32_HAL_BUFFER_TOO_SMALL:
      return PSA_ERROR_BUFFER_TOO_SMALL;

    case STM32_HAL_BAD_STATE:
      return PSA_ERROR_BAD_STATE;

    case STM32_HAL_INVALID_ARGUMENT:
      return PSA_ERROR_INVALID_ARGUMENT;

    case STM32_HAL_INVALID_SIGNATURE:
      return PSA_ERROR_INVALID_SIGNATURE;

    case STM32_HAL_OUT_OF_MEMORY:
      return PSA_ERROR_INSUFFICIENT_MEMORY;

    case STM32_HAL_ERROR:
    default:
      return PSA_ERROR_HARDWARE_FAILURE;
  }
}

#if defined(STM32_HAL_PSA_SIGNATURE_DRIVER_ENABLED) || defined(STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED)

psa_status_t psa_to_stm32_hal_curve_id(
  const psa_key_attributes_t *attributes,
  STM32_HalEcIdTypeDef *curve_id)
{
  *curve_id = STM32_HAL_EC_CURVE_COUNT;
  psa_ecc_family_t curve_family = PSA_KEY_TYPE_ECC_GET_FAMILY(psa_get_key_type(attributes));
  size_t curve_bits = psa_get_key_bits(attributes);

  switch (curve_family)
  {
    case PSA_ECC_FAMILY_BRAINPOOL_P_R1:
      switch (curve_bits)
      {
#if defined(PSA_WANT_ECC_BRAINPOOL_P_R1_256)
        case 256:
          *curve_id = STM32_HAL_EC_CURVE_BRAINPOOL_P256R1;
          break;
#endif /* PSA_WANT_ECC_BRAINPOOL_P_R1_256 */
#if defined(PSA_WANT_ECC_BRAINPOOL_P_R1_384)
        case 384:
          *curve_id = STM32_HAL_EC_CURVE_BRAINPOOL_P384R1;
          break;
#endif /* PSA_WANT_ECC_BRAINPOOL_P_R1_384 */
#if defined(PSA_WANT_ECC_BRAINPOOL_P_R1_512)
        case 512:
          *curve_id = STM32_HAL_EC_CURVE_BRAINPOOL_P512R1;
          break;
#endif /* PSA_WANT_ECC_BRAINPOOL_P_R1_512 */
        default:
          return PSA_ERROR_NOT_SUPPORTED;
      }
      break;

    case PSA_ECC_FAMILY_SECP_R1:
      switch (curve_bits)
      {
#if defined(PSA_WANT_ECC_SECP_R1_256)
        case 256:
          *curve_id = STM32_HAL_EC_CURVE_P256R1;
          break;
#endif /* PSA_WANT_ECC_SECP_R1_256 */
#if defined(PSA_WANT_ECC_SECP_R1_384)
        case 384:
          *curve_id = STM32_HAL_EC_CURVE_P384R1;
          break;
#endif /* PSA_WANT_ECC_SECP_R1_384 */
#if defined(PSA_WANT_ECC_SECP_R1_521)
        case 521:
          *curve_id = STM32_HAL_EC_CURVE_P521R1;
          break;
#endif /* PSA_WANT_ECC_SECP_R1_521 */
        default:
          return PSA_ERROR_NOT_SUPPORTED;
      }
      break;

    case PSA_ECC_FAMILY_SECP_K1:
      switch (curve_bits)
      {
#if defined(PSA_WANT_ECC_SECP_K1_256)
        case 256:
          *curve_id = STM32_HAL_EC_CURVE_P256K1;
          break;
#endif /* PSA_WANT_ECC_SECP_K1_256 */
        default:
          return PSA_ERROR_NOT_SUPPORTED;
      }
      break;
    default:
      return PSA_ERROR_NOT_SUPPORTED;
  }
  return PSA_SUCCESS;
}

#endif /* STM32_HAL_PSA_SIGNATURE_DRIVER_ENABLED || STM32_HAL_PSA_KEY_AGREEMENT_DRIVER_ENABLED */
