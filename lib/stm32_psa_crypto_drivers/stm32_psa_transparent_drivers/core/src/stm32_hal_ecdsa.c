/**
  ******************************************************************************
  * @file    stm32_hal_ecdsa.c
  * @brief   Implementation of STM32 ECDSA core module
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
#include "stm32_hal_ecdsa.h"
#include "stm32_hal_pka.h"
#include "stm32_hal_private.h"
#include "stm32_hal_rng.h"
#include "stm32_soc_hal.h"

#include "psa/crypto.h"

#include <mbedtls/platform.h>
#include <mbedtls/platform_util.h>

#include <stdlib.h>
#include <string.h>

#if defined(STM32_HAL_ECDSA_DRIVER_ENABLED)

static void stm32_ecdsa_release_context(stm32_hal_ecdsa_ctx_t *ctx)
{
  stm32_hal_pka_release_hal_hw(&ctx->pka_ctx);

  memset(ctx, 0, sizeof(*ctx));
}

/**
  * @brief  Adjust a digest to the length of the curve prime order.
  * @details If the input digest is shorter than the required length, it is
  *          left-padded with zeroes. If it is longer, only the leading bytes
  *          up to the required length are copied.
  * @param  p_hash        Pointer to the input digest.
  * @param  hash_length   Length of the input digest, in bytes.
  * @param  p_digest      Pointer to the output digest buffer.
  * @param  digest_length Required output digest length, in bytes.
  * @retval None
  */
static void STM32_HalEcdsaAdjustDigest(const uint8_t *p_hash, uint8_t hash_length,
                                       uint8_t *p_digest, uint8_t digest_length)
{
  uint8_t i = 0U;  /* Counter */

  if (hash_length < digest_length)
  {
    /* Padding of p_hash at the beginning */
    for (i = 0; i < (digest_length - hash_length); i++)
    {
      p_digest[i] = 0x00;
    }

    /* Copy the digest */
    (void)memcpy(&p_digest[digest_length - hash_length], p_hash, hash_length);
  }
  else /* (hash_length >= digest_length) */
  {
    /* Copy only the first digest_length bytes of the digest */
    (void)memcpy(p_digest, p_hash, digest_length);
  }
}

/* HAL abstraction helper function to compute a ECDSA signature */
static STM32_HalStatusTypeDef hal_compute_signature(struct stm32_hal_pka_ctx_t *ctx,
                                                    STM32_HalEcParamTypeDef *ec_param,
                                                    const uint8_t *private_key,
                                                    const uint8_t *hash,
                                                    const uint8_t *k,
                                                    uint8_t *signature)
{
#ifdef STM32_PKA_HAL_V2
  hal_pka_ecdsa_signature_protect_result_t ecdsa_result = {
    .p_r_sign = signature,
    .p_s_sign = signature + ec_param->prime_order_size,
  };
  hal_pka_ecdsa_signature_protect_config_t ecdsa_param = {
    .prime_order_size_byte = ec_param->prime_order_size,
    .modulus_size_byte = ec_param->modulus_size,
    .coeff_sign = ec_param->a_sign,
    .p_coeff = ec_param->a_abs,
    .p_coeff_b = ec_param->b,
    .p_modulus = ec_param->modulus,
    .p_base_pt_x = ec_param->pointx,
    .p_base_pt_y = ec_param->pointy,
    .p_prime_order = ec_param->prime_order,
    .p_hash = hash,
    .p_private_key = (uint8_t *)private_key,
    .p_integer = k,
  };
  uint32_t sign_out_size;

  if (HAL_PKA_ECDSA_SetConfigSignatureProtect(&ctx->hal_handle, &ecdsa_param) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
  if (HAL_PKA_Compute(&ctx->hal_handle, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  sign_out_size = HAL_PKA_ECDSA_GetResultSignatureProtect(&ctx->hal_handle,
                                                          &ecdsa_result, NULL,
							  ec_param->prime_order_size);
  if ((sign_out_size == 0) || (sign_out_size > ec_param->prime_order_size))
  {
    return STM32_HAL_ERROR;
  }
  if (sign_out_size < ec_param->prime_order_size)
  {
    uint32_t gap = ec_param->prime_order_size - sign_out_size;

    memmove(ecdsa_result.p_r_sign + gap, ecdsa_result.p_r_sign, sign_out_size);
    memset(ecdsa_result.p_r_sign, 0, gap);
    memmove(ecdsa_result.p_s_sign + gap, ecdsa_result.p_s_sign, sign_out_size);
    memset(ecdsa_result.p_s_sign, 0, gap);
  }
#else
  PKA_ECDSASignOutTypeDef ecdsa_result = {
    .RSign = signature,
    .SSign = signature + ec_param->prime_order_size,
  };
  PKA_ECDSASignInTypeDef ecdsa_param = {
    .primeOrderSize = ec_param->prime_order_size,
    .modulusSize = ec_param->modulus_size,
    .coefSign = ec_param->a_sign,
    .coef = ec_param->a_abs,
#if !(defined(STM32WB) || defined(STM32L5))
    .coefB = ec_param->b,
#endif
    .modulus = ec_param->modulus,
    .basePointX = ec_param->pointx,
    .basePointY = ec_param->pointy,
    .primeOrder = ec_param->prime_order,
    .hash = hash,
    .privateKey = (uint8_t *)private_key,
    .integer = k,
  };

  if (HAL_PKA_ECDSASign(&ctx->hal_handle, &ecdsa_param, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  HAL_PKA_ECDSASign_GetResult(&ctx->hal_handle, &ecdsa_result, NULL);
#endif

  return STM32_HAL_SUCCESS;
}

/**
  * @brief  Sign a hash using an ECC private key and the PKA accelerator.
  * @param  curve_id           Identifier of the elliptic curve.
  * @param  p_key_buffer       Pointer to the ECC private key buffer.
  * @param  p_hash             Pointer to the hash to be signed.
  * @param  hash_length        Length of the hash in bytes.
  * @param  p_signature        Pointer to the output signature buffer.
  * @param  signature_size     Size of the output signature buffer in bytes.
  * @param  p_signature_length Pointer to the variable receiving the signature
  *                            length in bytes.
  * @note   The signature is returned as the fixed-width concatenation of R and
  *         S, each occupying the curve prime-order size in bytes.
  * @retval STM32_HAL_SUCCESS  Signature generation completed successfully.
  * @retval STM32_HAL_ERROR    Signature generation failed.
  */
STM32_HalStatusTypeDef STM32_HalEcdsaSignHash(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *p_key_buffer,
  const uint8_t *p_hash,
  size_t hash_length,
  uint8_t *p_signature,
  size_t signature_size,
  size_t *p_signature_length)
{
  STM32_HalStatusTypeDef status = STM32_HAL_ERROR;
  STM32_HalEcParamTypeDef *ec_param = NULL;
  stm32_hal_ecdsa_ctx_t ctx = {0};
  uint8_t *p_digest = NULL;
  uint8_t *k = NULL;

  ec_param = (STM32_HalEcParamTypeDef *)STM32_HalEcGetCurveParam(curve_id);
  if (ec_param == NULL)
  {
    return STM32_HAL_ERROR_NOT_SUPPORTED;
  }

  if (signature_size < (2U * ec_param->prime_order_size))
  {
    return STM32_HAL_BUFFER_TOO_SMALL;
  }

  k = mbedtls_calloc(ec_param->prime_order_size, sizeof(uint8_t));
  if (k == NULL)
  {
    return STM32_HAL_OUT_OF_MEMORY;
  }

  p_digest = mbedtls_calloc(ec_param->prime_order_size, sizeof(uint8_t));
  if (p_digest == NULL)
  {
    mbedtls_free(k);
    return STM32_HAL_OUT_OF_MEMORY;
  }

  /* Generate integer random k */
#ifdef __ZEPHYR__
  psa_generate_random(k, ec_param->prime_order_size);
#else
  STM32_RNGGetRandom(k, ec_param->prime_order_size, &output_length);
#endif

#if defined(STM32L5) || defined(STM32WB)
  /*
   * Nonce shall not exceed the curve order. Handle specific case for 521 bit
   * supported curves (secp521r1): force the 7 most significant bits to 0.
   * This is needed only on STM32L5xx and STM32WBxx, other SoCs PKA support
   * accomodate with the unexpected bits.
   */
  if (curve_id == STM32_HAL_EC_CURVE_P521R1)
  {
    k[0] &= 0x01;
  }
#endif

  /* Prepare the digest */
  STM32_HalEcdsaAdjustDigest(p_hash, hash_length,
                             p_digest, ec_param->prime_order_size);

  status = stm32_hal_pka_get_hal_hw(&ctx.pka_ctx);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }

  status = hal_compute_signature(&ctx.pka_ctx, ec_param, p_key_buffer, p_digest, k, p_signature);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }

  *p_signature_length = 2U * ec_param->prime_order_size;
  status = STM32_HAL_SUCCESS;

exit:
  stm32_hal_pka_put_hal_hw();
  stm32_ecdsa_release_context(&ctx);

  if (k != NULL)
  {
    mbedtls_platform_zeroize(k, ec_param->prime_order_size);
    mbedtls_free(k);
  }

  if (p_digest != NULL)
  {
    mbedtls_platform_zeroize(p_digest, ec_param->prime_order_size);
    mbedtls_free(p_digest);
  }

  mbedtls_platform_zeroize(&ctx, sizeof(ctx));

  return status;
}

/* HAL abstraction helper function to extract a public key from a key pair */
static STM32_HalStatusTypeDef hal_get_public_key(struct stm32_hal_pka_ctx_t *ctx,
                                                 STM32_HalEcParamTypeDef *ec_param,
                                                 uint8_t *public_key,
                                                 size_t public_key_size,
                                                 const uint8_t *private_key,
                                                 size_t private_key_size)
{
#ifdef STM32_PKA_HAL_V2
  hal_pka_ecc_mul_protect_config_t keygen_in = {
    .p_scalar_mul = private_key,
    .scalar_mul_size_byte = private_key_size,
    .prime_order_size_byte = ec_param->prime_order_size,
    .modulus_size_byte = ec_param->modulus_size,
    .p_modulus = ec_param->modulus,
    .coeff_sign = ec_param->a_sign,
    .p_coeff_a = ec_param->a_abs,
    .p_coeff_b = ec_param->b,
    .p_prime_order = ec_param->prime_order,
    .p_pt_x = (uint8_t *)ec_param->pointx,
    .p_pt_y = (uint8_t *)ec_param->pointy,
  };
  hal_pka_ecc_mul_protect_result_t keygen_out = {
    .p_pt_x = public_key + 1,
    .p_pt_y = public_key + 1 + ec_param->modulus_size,
  };
  uint32_t out_size;

  if (HAL_PKA_ECC_SetConfigMulProtect(&ctx->hal_handle, &keygen_in) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
  if (HAL_PKA_Compute(&ctx->hal_handle, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  out_size = HAL_PKA_ECC_GetResultMulProtect(&ctx->hal_handle, &keygen_out);
  if (out_size == 0)
  {
    return STM32_HAL_ERROR;
  }
  if (out_size < ec_param->modulus_size)
  {
    uint32_t gap = ec_param->modulus_size - out_size;

    memmove(keygen_out.p_pt_x + gap, keygen_out.p_pt_x, out_size);
    memset(keygen_out.p_pt_x, 0, gap);
    memmove(keygen_out.p_pt_y + gap, keygen_out.p_pt_y, out_size);
    memset(keygen_out.p_pt_y, 0, gap);
  }
#elif defined(STM32WB) || defined(STM32L5)
  PKA_ECCMulInTypeDef keygen_in = {
    .scalarMul = (uint8_t *)private_key,
    .scalarMulSize = private_key_size,
    .modulusSize = ec_param->modulus_size,
    .modulus = ec_param->modulus,
    .coefSign = ec_param->a_sign,
    .coefA = ec_param->a_abs,
    .pointX = (uint8_t *)ec_param->pointx,
    .pointY = (uint8_t *)ec_param->pointy,
  };
  PKA_ECCMulOutTypeDef keygen_out = {
    .ptX = public_key + 1U,
    .ptY = public_key + 1U + ec_param->modulus_size,
  };


  if (HAL_PKA_ECCMul(&ctx->hal_handle, &keygen_in, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  HAL_PKA_ECCMul_GetResult(&ctx->hal_handle, &keygen_out);
#else /* STM32_PKA_HAL_V2 */
  PKA_ECCMulExInTypeDef keygen_in = {
    .scalarMul = (uint8_t *)private_key,
    .scalarMulSize = private_key_size,
    .primeOrderSize = ec_param->prime_order_size,
    .modulusSize = ec_param->modulus_size,
    .modulus = ec_param->modulus,
    .coefSign = ec_param->a_sign,
    .coefA = ec_param->a_abs,
    .coefB = ec_param->b,
    .primeOrder = ec_param->prime_order,
    .pointX = (uint8_t *)ec_param->pointx,
    .pointY = (uint8_t *)ec_param->pointy,
  };
  PKA_ECCMulOutTypeDef keygen_out = {
    .ptX = public_key + 1U,
    .ptY = public_key + 1U + ec_param->modulus_size,
  };

  if (HAL_PKA_ECCMulEx(&ctx->hal_handle, &keygen_in, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  HAL_PKA_ECCMul_GetResult(&ctx->hal_handle, &keygen_out);
#endif /* STM32_PKA_HAL_V2 */

  public_key[0] = 0x04U;

  return STM32_HAL_SUCCESS;
}

/* HAL abstraction helper function to verify a ECDSA signature */
static STM32_HalStatusTypeDef hal_verify_signature(struct stm32_hal_pka_ctx_t *ctx,
                                                    STM32_HalEcParamTypeDef *ec_param,
                                                    const uint8_t *public_key,
                                                    const uint8_t *hash,
                                                    const uint8_t *signature)
{
#ifdef STM32_PKA_HAL_V2
  hal_pka_ecdsa_verif_config_t ecdsa_param = {
    .prime_order_size_byte = ec_param->prime_order_size,
    .modulus_size_byte = ec_param->modulus_size,
    .coeff_sign = ec_param->a_sign,
    .p_coeff = ec_param->a_abs,
    .p_modulus = ec_param->modulus,
    .p_base_pt_x = ec_param->pointx,
    .p_base_pt_y = ec_param->pointy,
    .p_prime_order = ec_param->prime_order,
    .p_hash = hash,
    .p_pub_key_curve_pt_x = public_key + 1U,
    .p_pub_key_curve_pt_y = public_key + ec_param->modulus_size + 1U,
    .p_r_sign = signature,
    .p_s_sign = signature + ec_param->prime_order_size,
  };

  if (HAL_PKA_ECDSA_SetConfigVerifSignature(&ctx->hal_handle, &ecdsa_param) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
  if (HAL_PKA_Compute(&ctx->hal_handle, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  if (HAL_PKA_ECDSA_IsValidVerifSignature(&ctx->hal_handle) != PKA_ECDSA_SIGNATURE_VALID)
  {
    return STM32_HAL_INVALID_SIGNATURE;
  }
#else
  PKA_ECDSAVerifInTypeDef ecdsa_param = {
    .primeOrderSize = ec_param->prime_order_size,
    .modulusSize = ec_param->modulus_size,
    .coefSign = ec_param->a_sign,
    .coef = ec_param->a_abs,
    .modulus = ec_param->modulus,
    .basePointX = ec_param->pointx,
    .basePointY = ec_param->pointy,
    .primeOrder = ec_param->prime_order,
    .hash = hash,
    .pPubKeyCurvePtX = public_key + 1U,
    .pPubKeyCurvePtY = public_key + ec_param->modulus_size + 1U,
    .RSign = signature,
    .SSign = signature + ec_param->prime_order_size,
  };

  if (HAL_PKA_ECDSAVerif(&ctx->hal_handle, &ecdsa_param, ST_ECDSA_TIMEOUT) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }

  if (HAL_PKA_ECDSAVerif_IsValidSignature(&ctx->hal_handle) != 1U)
  {
    return STM32_HAL_INVALID_SIGNATURE;
  }
#endif /* STM32_PKA_HAL_V2 */

  return STM32_HAL_SUCCESS;
}

/**
  * @brief  Verify an ECDSA signature using the PKA hardware accelerator.
  * @param  curve_id          Identifier of the elliptic curve.
  * @param  p_key_buffer      Pointer to the ECC public key in uncompressed
  *                           point format.
  * @param  key_buffer_size   Length of the uncompressed ECC public key point
  * @param  p_hash            Pointer to the hash to be verified.
  * @param  hash_length       Length of the hash in bytes.
  * @param  p_signature       Pointer to the signature buffer containing the
  *                           fixed-width R and S values.
  * @param  signature_length  Actual signature length in bytes.
  * @retval STM32_HAL_SUCCESS Signature verification completed successfully.
  * @retval STM32_HAL_ERROR   Signature verification failed.
  */
STM32_HalStatusTypeDef STM32_HalEcdsaVerifyHash(
  STM32_HalEcIdTypeDef curve_id,
  const uint8_t *p_key_buffer,
  size_t key_buffer_size,
  const uint8_t *p_hash,
  size_t hash_length,
  const uint8_t *p_signature,
  size_t signature_length)
{
  STM32_HalStatusTypeDef status = STM32_HAL_ERROR;
  STM32_HalEcParamTypeDef *ec_param = NULL;
  stm32_hal_ecdsa_ctx_t ctx = {0};
  uint8_t *p_digest = NULL;
  uint8_t *derived_public_key = NULL;
  const uint8_t *public_key = p_key_buffer;
  size_t private_key_size = 0U;
  size_t public_key_size = 0U;

  ec_param = (STM32_HalEcParamTypeDef *)STM32_HalEcGetCurveParam(curve_id);
  if (ec_param == NULL)
  {
    return STM32_HAL_ERROR_NOT_SUPPORTED;
  }

  if (signature_length != (2U * ec_param->prime_order_size))
  {
    return STM32_HAL_INVALID_SIGNATURE;
  }

  private_key_size = ec_param->prime_order_size;
  public_key_size = 1U + (2U * ec_param->modulus_size);

  status = stm32_hal_pka_get_hal_hw(&ctx.pka_ctx);
  if (status != STM32_HAL_SUCCESS)
  {
    return status;
  }

  if ((key_buffer_size == public_key_size) && (p_key_buffer[0] == 0x04U))
  {
    status = hal_ec_public_key_valid(&ctx.pka_ctx, ec_param, p_key_buffer, key_buffer_size);
    if (status != STM32_HAL_SUCCESS)
    {
      goto exit;
    }

    /* Reset PKA RAM after key validation for ECDSA computation to succeed */
    stm32_hal_pka_reset_internal_ram(&ctx.pka_ctx);

    public_key = p_key_buffer;
  }
  else if (key_buffer_size == private_key_size)
  {
    /* Generate public key from the privat²e key */
    derived_public_key = mbedtls_calloc(public_key_size, sizeof(uint8_t));
    if (derived_public_key == NULL)
    {
      status = STM32_HAL_OUT_OF_MEMORY;
      goto exit;
    }

    status = hal_get_public_key(&ctx.pka_ctx, ec_param, derived_public_key, public_key_size,
                                p_key_buffer, key_buffer_size);
    if (status != STM32_HAL_SUCCESS)
    {
      goto exit;
    }

    public_key = derived_public_key;
  }
  else
  {
    status = STM32_HAL_INVALID_ARGUMENT;
    goto exit;
  }

  /* Prepare the digest */
  p_digest = mbedtls_calloc(1, ec_param->prime_order_size);
  if (p_digest == NULL)
  {
    status = STM32_HAL_OUT_OF_MEMORY;
    goto exit;
  }

  STM32_HalEcdsaAdjustDigest(p_hash, hash_length,
                             p_digest, ec_param->prime_order_size);

  status = hal_verify_signature(&ctx.pka_ctx, ec_param, public_key, p_digest, p_signature);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }

  status = STM32_HAL_SUCCESS;

exit:
  stm32_hal_pka_put_hal_hw();
  stm32_ecdsa_release_context(&ctx);

  if (p_digest != NULL)
  {
    mbedtls_platform_zeroize(p_digest, ec_param->prime_order_size);
    mbedtls_free(p_digest);
  }

  if (derived_public_key != NULL)
  {
    mbedtls_platform_zeroize(derived_public_key, public_key_size);
    mbedtls_free(derived_public_key);
  }

  mbedtls_platform_zeroize(&ctx, sizeof(ctx));

  return status;
}

#endif /* STM32_HAL_ECDSA_DRIVER_ENABLED */
