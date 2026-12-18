/**
  ******************************************************************************
  * @file    stm32_hal_pka.c
  * @brief   Implementation of STM32 PKA core module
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
#include "stm32_hal_core_config.h"
#include "stm32_hal_ec.h"
#include "stm32_hal_pka.h"
#include "stm32_hal_types.h"
#include "stm32_hal_private.h"
#include "stm32_soc_hal.h"

#ifndef MBEDTLS_ALLOW_PRIVATE_ACCESS
#define MBEDTLS_ALLOW_PRIVATE_ACCESS
#endif

#include <mbedtls/private/bignum.h>
#include <mbedtls/platform.h>
#include <mbedtls/platform_util.h>
#include <mbedtls/threading.h>

#include <stdio.h>

#if defined(STM32_HAL_PKA_DRIVER_ENABLED)

/*
 * HAL_PKA_ENABLE_CLOCK() and HAL_PKA_DISABLE_CLOCK() helper macros.
 * Equivalent macros for RNG clock enable is also needed.
 */
#ifdef STM32_PKA_HAL_V2
#define HAL_PKA_ENABLE_CLOCK()      HAL_RCC_PKA_EnableClock()
#define HAL_PKA_DISABLE_CLOCK()     HAL_RCC_PKA_DisableClock()
#define HAL_RNG_ENABLE_CLOCK()      HAL_RCC_RNG_EnableClock()
#else
#define HAL_PKA_ENABLE_CLOCK()      __HAL_RCC_PKA_CLK_ENABLE()
#define HAL_PKA_DISABLE_CLOCK()     __HAL_RCC_PKA_CLK_DISABLE()
 #ifdef __HAL_RCC_RNG1_CLK_ENABLE
#define HAL_RNG_ENABLE_CLOCK()      __HAL_RCC_RNG1_CLK_ENABLE()
 #else
#define HAL_RNG_ENABLE_CLOCK()      __HAL_RCC_RNG_CLK_ENABLE()
 #endif /* __HAL_RCC_RNG1_CLK_ENABLE */
#endif /* STM32_PKA_HAL_V2 */

/**
  * struct stm32_pka_device - State of the STM32 PKA device
  *
  * @mutex - Multithread access protection
  * @operation_refcount - Opened operations counter
  */
struct stm32_pka_device
{
#ifdef MBEDTLS_THREADING_C
  mbedtls_threading_mutex_t mutex;
#endif /* MBEDTLS_THREADING_C */
  unsigned int operation_refcount;
};

static struct stm32_pka_device stm32_hal_pka_device_state;

/**
  * Local helper functions to manage PKA device state and accesses.
  */

/* Lock mutex for PKA device access */
static void stm32_hal_pka_device_lock(void)
{
#ifdef MBEDTLS_THREADING_C
  mbedtls_mutex_lock(&stm32_hal_pka_device_state.mutex);
#endif
}

/* Unlock mutex for PKA device access */
static void stm32_hal_pka_device_unlock(void)
{
#ifdef MBEDTLS_THREADING_C
  mbedtls_mutex_unlock(&stm32_hal_pka_device_state.mutex);
#endif
}

/*
 * Increment the number of active operations.
 * Device must be locked when this function is called.
 * Return true if first operation, false otherwise
 */
static bool stm32_hal_pka_device_increment_refcount(void)
{
  if (stm32_hal_pka_device_state.operation_refcount == ~0)
  {
    while (1)
    {
      /* Panic */
    }
  }

  stm32_hal_pka_device_state.operation_refcount++;

  return stm32_hal_pka_device_state.operation_refcount == 1;
}

/*
 * Decrement the number of active operations.
 * Device must be locked when this function is called.
 * Return true if last operation, false otherwise
 */
static bool stm32_hal_pka_device_decrement_refcount(void)
{
  if (stm32_hal_pka_device_state.operation_refcount > 0)
  {
    stm32_hal_pka_device_state.operation_refcount--;
  }

  return stm32_hal_pka_device_state.operation_refcount == 0;
}

/*
 * Enable STM32 PKA device clock
 * Device must be locked when this function is called.
 */
static void stm32_hal_pka_device_enable_clock(void)
{
  HAL_PKA_ENABLE_CLOCK();
  HAL_RNG_ENABLE_CLOCK();
}

/*
 * Disable STM32 PKA device clock
 * Device must be locked when this function is called.
 */
static void stm32_hal_pka_device_disable_clock(void)
{
  HAL_PKA_DISABLE_CLOCK();
  /* Intentionally not disabling the RNG clock */
}

/**
 * @brief  Reset the PKA peripheral internal RAM.
 * @param  ctx Pointer to the PKA context.
 * @retval STM32_HAL_SUCCESS PKA initialization completed successfully.
 * @retval STM32_HAL_ERROR PKA initialization failed.
 */
STM32_HalStatusTypeDef stm32_hal_pka_reset_internal_ram(stm32_hal_pka_ctx_t *ctx)
{
#ifdef STM32_PKA_HAL_V2
  if (HAL_PKA_RAMMassErase(&ctx->hal_handle) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
#else
  HAL_PKA_RAMReset(&ctx->hal_handle);
#endif

  return STM32_HAL_SUCCESS;
}

/**
  * @brief  Initialize the PKA peripheral.
  * @param  ctx Pointer to the PKA context.
  * @retval STM32_HAL_SUCCESS PKA initialization completed successfully.
  * @retval STM32_HAL_ERROR PKA initialization failed.
  */
STM32_HalStatusTypeDef stm32_hal_pka_get_hal_hw(stm32_hal_pka_ctx_t *ctx)
{
  STM32_HalStatusTypeDef status;

  stm32_hal_pka_device_lock();

  ASSERT(!ctx->hal_initialized);

  if (stm32_hal_pka_device_increment_refcount())
  {
    stm32_hal_pka_device_enable_clock();
  }

  (void)memset(&ctx->hal_handle, 0, sizeof(ctx->hal_handle));

#ifdef STM32_PKA_HAL_V2
  if ((HAL_PKA_Init(&ctx->hal_handle, HAL_PKA1) != HAL_OK) ||
      (HAL_PKA_RAMMassErase(&ctx->hal_handle) != HAL_OK))
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
#else
  ctx->hal_handle.Instance = PKA;
  if (HAL_PKA_Init(&ctx->hal_handle) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }

  HAL_PKA_RAMReset(&ctx->hal_handle);
#endif

  ctx->hal_initialized = true;

  status = STM32_HAL_SUCCESS;

exit:
  if (status != STM32_HAL_SUCCESS)
  {
    (void)HAL_PKA_DeInit(&ctx->hal_handle);

    if (stm32_hal_pka_device_decrement_refcount())
    {
      stm32_hal_pka_device_disable_clock();
    }

    stm32_hal_pka_device_unlock();
  }

  return status;
}

void stm32_hal_pka_put_hal_hw(void)
{
  stm32_hal_pka_device_unlock();
}

/**
  * @brief  Release access to PKA and Deinitialize the PKA peripheral.
  * @param  ctx Pointer to the PKA context handle.
  */
void stm32_hal_pka_release_hal_hw(stm32_hal_pka_ctx_t *ctx)
{
  if (ctx->hal_initialized)
  {
    stm32_hal_pka_device_lock();

    (void)HAL_PKA_DeInit(&ctx->hal_handle);

    if (stm32_hal_pka_device_decrement_refcount())
    {
      stm32_hal_pka_device_disable_clock();
    }

    stm32_hal_pka_device_unlock();

    ctx->hal_initialized = false;
  }
}

STM32_HalStatusTypeDef hal_ec_public_key_valid(stm32_hal_pka_ctx_t *ctx,
                                               const STM32_HalEcParamTypeDef *ec_param,
                                               const uint8_t *public_key_binary,
                                               size_t public_key_length)
{
  STM32_HalStatusTypeDef status;
#if !(defined(STM32WB) || defined(STM32L5))
  uint8_t *montgomery_r2 = NULL;
#endif
  stm32_hal_status_t hal_ret;
#ifdef STM32_PKA_HAL_V2
  hal_pka_point_check_config_t pointcheck_in = {0};
  hal_pka_montgomery_config_t montgomery_param_in = {0};
  uint32_t out_size = 0;
#else
  PKA_PointCheckInTypeDef pointcheck_in = {0};
#if !(defined(STM32WB) || defined(STM32L5))
  PKA_MontgomeryParamInTypeDef montgomery_param_in = {0};
#endif
#endif
  bool coord_in_bounds;
  size_t coord_byte_size;
  const uint8_t *x_bin, *y_bin;
  mbedtls_mpi p_mpi, x_mpi, y_mpi;

  coord_byte_size = (public_key_length - 1) / 2;
  x_bin = public_key_binary + 1U;
  y_bin = public_key_binary + ec_param->modulus_size + 1U;

  /* Curve point coordinates must be normalized for our checks */
  mbedtls_mpi_init(&p_mpi);
  mbedtls_mpi_init(&x_mpi);
  mbedtls_mpi_init(&y_mpi);

  coord_in_bounds = (mbedtls_mpi_read_binary(&p_mpi, ec_param->modulus, ec_param->modulus_size) == 0) &&
                    (mbedtls_mpi_read_binary(&x_mpi, x_bin, coord_byte_size) == 0) &&
                    (mbedtls_mpi_read_binary(&y_mpi, y_bin, coord_byte_size) == 0) &&
                    (mbedtls_mpi_cmp_int(&x_mpi, 0) > 0) &&
                    (mbedtls_mpi_cmp_int(&x_mpi, 0) > 0) &&
                    (mbedtls_mpi_cmp_mpi(&x_mpi, &p_mpi) < 0) &&
                    (mbedtls_mpi_cmp_mpi(&x_mpi, &p_mpi) < 0);

  mbedtls_mpi_free(&p_mpi);
  mbedtls_mpi_free(&x_mpi);
  mbedtls_mpi_free(&y_mpi);

  if (!coord_in_bounds)
  {
    return STM32_HAL_INVALID_ARGUMENT;
  }

#if !(defined(STM32WB) || defined(STM32L5))
  montgomery_r2 = mbedtls_calloc(ec_param->modulus_size, sizeof(uint8_t));
  if (montgomery_r2 == NULL)
  {
     return STM32_HAL_OUT_OF_MEMORY;
  }
#endif

#ifdef STM32_PKA_HAL_V2
  /* Get Montgomery R2 parameters */
  montgomery_param_in = (hal_pka_montgomery_config_t){
    .size_byte = ec_param->modulus_size,
    .p_operand = ec_param->modulus,
  };

  hal_ret = HAL_PKA_SetConfigMontgomery(&ctx->hal_handle, &montgomery_param_in);
  if (hal_ret != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  if (HAL_PKA_Compute(&ctx->hal_handle, ST_ECDH_TIMEOUT) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }

  out_size = HAL_PKA_GetResultMontgomery(&ctx->hal_handle, montgomery_r2);
  if (out_size == 0)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  if (out_size != ec_param->modulus_size)
  {
    memmove(montgomery_r2 + ec_param->modulus_size - out_size, montgomery_r2, out_size);
    memset(montgomery_r2, 0, ec_param->modulus_size - out_size);
  }

  /* Check point is in curve */
  pointcheck_in = (hal_pka_point_check_config_t){
    .modulus_size_byte = ec_param->modulus_size,
    .p_modulus = ec_param->modulus,
    .coeff_sign = ec_param->a_sign,
    .p_coeff_a = ec_param->a_abs,
    .p_coeff_b = ec_param->b,
    .p_montgomery_param = (const uint8_t *)montgomery_r2,
    .p_pt_x = public_key_binary + 1U,
    .p_pt_y = public_key_binary + ec_param->modulus_size + 1U,
  };

  hal_ret = HAL_PKA_ECC_SetConfigPointCheck(&ctx->hal_handle, &pointcheck_in);
  if (hal_ret != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  if (HAL_PKA_Compute(&ctx->hal_handle, ST_ECDH_TIMEOUT) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  if (HAL_PKA_ECC_IsPointCheckOnCurve(&ctx->hal_handle) != PKA_ECC_POINT_ON_CURVE)
  {
    status = STM32_HAL_INVALID_ARGUMENT;
    goto exit;
  }
#else

#if !(defined(STM32WB) || defined(STM32L5))
  /* Get Montgomery R2 parameters */
  montgomery_param_in = (PKA_MontgomeryParamInTypeDef){
    .size = ec_param->modulus_size,
    .pOp1 = ec_param->modulus,
  };

  if (HAL_PKA_MontgomeryParam(&ctx->hal_handle, &montgomery_param_in, ST_ECDH_TIMEOUT) != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  HAL_PKA_MontgomeryParam_GetResult(&ctx->hal_handle, (uint32_t *)montgomery_r2);
#endif

  /* Check point is in curve */
  pointcheck_in = (PKA_PointCheckInTypeDef){
    .modulusSize = ec_param->modulus_size,
    .modulus = ec_param->modulus,
    .coefSign = ec_param->a_sign,
    .coefA = ec_param->a_abs,
    .coefB = ec_param->b,
#if !(defined(STM32WB) || defined(STM32L5))
    .pMontgomeryParam = (uint32_t *)montgomery_r2,
#endif
    .pointX = public_key_binary + 1U,
    .pointY = public_key_binary + ec_param->modulus_size + 1U,
  };

  hal_ret = HAL_PKA_PointCheck(&ctx->hal_handle, &pointcheck_in, ST_ECDH_TIMEOUT);
  if (hal_ret != HAL_OK)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
  if (HAL_PKA_PointCheck_IsOnCurve(&ctx->hal_handle) != 1U)
  {
    status = STM32_HAL_INVALID_ARGUMENT;
    goto exit;
  }
#endif

  status = STM32_HAL_SUCCESS;

exit:
#if !(defined(STM32WB) || defined(STM32L5))
  mbedtls_free(montgomery_r2);
#endif

  return status;
}

#endif /* STM32_HAL_PKA_DRIVER_ENABLED */
