/**
  ******************************************************************************
  * @file    stm32_hal_ecdh.c
  * @brief   ECDH implementation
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

#include "stm32_hal_ecdh.h"
#include "stm32_hal_pka.h"
#include "stm32_hal_private.h"
#include "stm32_soc_hal.h"

#include <mbedtls/platform.h>
#include <mbedtls/platform_util.h>

#include <stdlib.h>
#include <string.h>

#ifdef STM32_HAL_ECDH_DRIVER_ENABLED

static void stm32_ecdh_release_context(stm32_hal_ecdh_ctx_t *ctx)
{
  stm32_hal_pka_release_hal_hw(&ctx->pka_ctx);

  mbedtls_platform_zeroize(ctx, sizeof(*ctx));
}

STM32_HalStatusTypeDef STM32_HalEcdh(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *key_buffer,
  size_t key_buffer_size,
  const uint8_t *peer_key,
  size_t peer_key_length,
  uint8_t *shared_secret,
  size_t shared_secret_size,
  size_t *shared_secret_length)
{
  STM32_HalStatusTypeDef status = STM32_HAL_ERROR;
  STM32_HalEcParamTypeDef *ec_param = NULL;
#ifdef STM32_PKA_HAL_V2
  hal_pka_ecc_mul_protect_config_t ecdh_in = {0};
  hal_pka_ecc_mul_protect_result_t ecdh_out = {0};
  uint8_t *mul_out_buf;
#elif defined(STM32WB) || defined(STM32L5)
  PKA_ECCMulInTypeDef ecdh_in = {0};
  PKA_ECCMulOutTypeDef ecdh_out = {0};
#else
  PKA_ECCMulExInTypeDef ecdh_in = {0};
  PKA_ECCMulOutTypeDef ecdh_out = {0};
#endif
  stm32_hal_ecdh_ctx_t ctx = {0};

  ec_param = (STM32_HalEcParamTypeDef *)STM32_HalEcGetCurveParam(curve_id);
  if (ec_param == NULL)
  {
    return STM32_HAL_ERROR_NOT_SUPPORTED;
  }

  if (shared_secret_size < ec_param->modulus_size)
  {
    return STM32_HAL_BUFFER_TOO_SMALL;
  }

  /*
   * Supporting only Weierstrass public key.
   * Shared secret (public key) size must be odd and must
   * match the private key size (I.e. is twice + 1 the
   * private key size).
   */
  if (((peer_key_length & 1) == 0) || ((peer_key_length / 2) != key_buffer_size))
  {
    return STM32_HAL_INVALID_ARGUMENT;
  }

  status = stm32_hal_pka_get_hal_hw(&ctx.pka_ctx);
  if (status != STM32_HAL_SUCCESS)
  {
    return status;
  }

  status = hal_ec_public_key_valid(&ctx.pka_ctx, ec_param, peer_key, peer_key_length);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }

#ifdef STM32_PKA_HAL_V2
  ecdh_in = (hal_pka_ecc_mul_protect_config_t){
    .p_scalar_mul = key_buffer,
    .scalar_mul_size_byte = key_buffer_size,
    .prime_order_size_byte = ec_param->prime_order_size,
    .modulus_size_byte = ec_param->modulus_size,
    .p_modulus = ec_param->modulus,
    .coeff_sign = ec_param->a_sign,
    .p_coeff_a = ec_param->a_abs,
    .p_coeff_b = ec_param->b,
    .p_prime_order = ec_param->prime_order,
    .p_pt_x = (uint8_t *)peer_key + 1U,
    .p_pt_y = (uint8_t *)peer_key + 1U + peer_key_length / 2U,
  };
  stm32_hal_status_t hal_ret;
  uint32_t out_size = 0;

  if (HAL_PKA_ECC_SetConfigMulProtect(&ctx.pka_ctx.hal_handle, &ecdh_in) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }

  mul_out_buf = mbedtls_calloc(1, (ec_param->modulus_size * 2) + 2);
  if (mul_out_buf == NULL)
  {
    status = STM32_HAL_OUT_OF_MEMORY;
    goto exit;
  }

  ecdh_out = (hal_pka_ecc_mul_protect_result_t){
    .p_pt_x = mul_out_buf,
    .p_pt_y = mul_out_buf + ec_param->modulus_size + 1,
  };

  hal_ret = HAL_PKA_Compute(&ctx.pka_ctx.hal_handle, ST_ECDH_TIMEOUT);
  if (hal_ret == HAL_OK)
  {
    out_size = HAL_PKA_ECC_GetResultMulProtect(&ctx.pka_ctx.hal_handle, &ecdh_out);
  }

  if ((hal_ret != HAL_OK) || (out_size == 0))
  {
    memset(mul_out_buf, 0, (ec_param->modulus_size * 2) + 2);
    mbedtls_free(mul_out_buf);
    status = STM32_HAL_ERROR;
    goto exit;
  }

  memcpy(shared_secret, mul_out_buf, out_size);
  memset(shared_secret + out_size, 0, ec_param->modulus_size - out_size);
  mbedtls_free(mul_out_buf);

#elif defined(STM32WB) || defined(STM32L5)
  ecdh_in = (PKA_ECCMulInTypeDef){
    .scalarMul = key_buffer,
    .scalarMulSize = key_buffer_size,
    .modulusSize = ec_param->modulus_size,
    .modulus = ec_param->modulus,
    .coefSign = ec_param->a_sign,
    .coefA = ec_param->a_abs,
    .pointX = (uint8_t *)peer_key + 1U,
    .pointY = (uint8_t *)peer_key + 1U + peer_key_length / 2U,
  };

  if (HAL_PKA_ECCMul(&ctx.pka_ctx.hal_handle, &ecdh_in, ST_ECDH_TIMEOUT) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }

  ecdh_out = (PKA_ECCMulOutTypeDef){
    .ptX = shared_secret,
  };

  HAL_PKA_ECCMul_GetResult(&ctx.pka_ctx.hal_handle, &ecdh_out);
#else
  ecdh_in = (PKA_ECCMulExInTypeDef){
    .scalarMul = key_buffer,
    .scalarMulSize = key_buffer_size,
    .primeOrderSize = ec_param->prime_order_size,
    .modulusSize = ec_param->modulus_size,
    .modulus = ec_param->modulus,
    .coefSign = ec_param->a_sign,
    .coefA = ec_param->a_abs,
    .coefB = ec_param->b,
    .primeOrder = ec_param->prime_order,
    .pointX = (uint8_t *)peer_key + 1U,
    .pointY = (uint8_t *)peer_key + 1U + peer_key_length / 2U,
  };

  if (HAL_PKA_ECCMulEx(&ctx.pka_ctx.hal_handle, &ecdh_in, ST_ECDH_TIMEOUT) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }

  ecdh_out = (PKA_ECCMulOutTypeDef){
    .ptX = shared_secret,
  };

  HAL_PKA_ECCMul_GetResult(&ctx.pka_ctx.hal_handle, &ecdh_out);
#endif

  *shared_secret_length = ec_param->modulus_size;

  status = STM32_HAL_SUCCESS;

exit:
  stm32_hal_pka_put_hal_hw();
  stm32_ecdh_release_context(&ctx);

  return status;
}

#endif /* STM32_HAL_ECDH_DRIVER_ENABLED */
