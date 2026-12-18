/**
  ******************************************************************************
  * @file    stm32_hal_aes.c
  * @author  MCD Application Team
  * @brief   Implementation of STM32 AES Middleware Core module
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

#include "stm32_hal_aes.h"
#include "stm32_hal_aes_private.h"
#include "stm32_hal_core_config.h"
#include "stm32_hal_private.h"
#include "stm32_soc_hal.h"

#include <mbedtls/threading.h>

#include <string.h>
#include <stdlib.h>

/* HAL_AES_DEVICE helper macro to identify the target device for AES crypto */
#if defined(STM32_USES_SAES_INSTANCE)
# ifdef STM32_AES_HAL_V2
#define HAL_AES_DEVICE   HAL_SAES
# else
#define HAL_AES_DEVICE   SAES
# endif /* STM32_AES_HAL_V2 */
#else
# ifdef STM32_AES_HAL_V2
#define HAL_AES_DEVICE   HAL_AES
# elif defined(AES1)
/* When 2 AES instances are integrated in, the SoC, only support AES1 */
#define HAL_AES_DEVICE   AES1
# elif defined(AES2)
#define HAL_AES_DEVICE   AES2
# elif defined(AES)
#define HAL_AES_DEVICE   AES
# elif defined(CRYP1)
/* When 2 CRYP instances are integrated in, the SoC, only support CRYP1 */
#define HAL_AES_DEVICE   CRYP1
# else
#define HAL_AES_DEVICE   CRYP
# endif /* STM32_AES_HAL_V2 */
#endif /* STM32_USES_SAES_INSTANCE */

/*
 * HAL_AES_ENABLE_CLOCK() and HAL_AES_DISABLE_CLOCK() helper macros.
 * HAL_RNG_ENABLE_CLOCK() helper for RNG clock enable is needed for SAES instances.
 */
#ifdef STM32_USES_SAES_INSTANCE
 #ifdef STM32_AES_HAL_V2
#define HAL_AES_ENABLE_CLOCK()  HAL_RCC_SAES_EnableClock()
#define HAL_AES_DISABLE_CLOCK() HAL_RCC_SAES_DisableClock()
#define HAL_RNG_ENABLE_CLOCK()  HAL_RCC_RNG_EnableClock()
#define HAL_AES_RESET_CYCLE()   HAL_RCC_SAES_Reset()
 #else
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_SAES_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_SAES_CLK_DISABLE()
  #ifdef __HAL_RCC_RNG1_CLK_ENABLE
#define HAL_RNG_ENABLE_CLOCK()  __HAL_RCC_RNG1_CLK_ENABLE()
  #else
#define HAL_RNG_ENABLE_CLOCK()  __HAL_RCC_RNG_CLK_ENABLE()
  #endif /* __HAL_RCC_RNG1_CLK_ENABLE */
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_SAES_FORCE_RESET(); __HAL_RCC_SAES_RELEASE_RESET(); } while (0)
 #endif /* STM32_AES_HAL_V2 */
#else
 #ifdef STM32_AES_HAL_V2
#define HAL_AES_ENABLE_CLOCK()  HAL_RCC_AES_EnableClock()
#define HAL_AES_DISABLE_CLOCK() HAL_RCC_AES_DisableClock()
#define HAL_AES_RESET_CYCLE()   HAL_RCC_AES_Reset()
 #elif defined(__HAL_RCC_AES1_CLK_ENABLE)
 /* When 2 AES instances are integrated in, the SoC, only support AES1 */
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_AES1_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_AES1_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_AES1_FORCE_RESET(); __HAL_RCC_AES1_RELEASE_RESET(); } while (0)
 #elif defined(__HAL_RCC_AES2_CLK_ENABLE)
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_AES2_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_AES2_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_AES2_FORCE_RESET(); __HAL_RCC_AES2_RELEASE_RESET(); } while (0)
 #elif defined(__HAL_RCC_AES_CLK_ENABLE)
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_AES_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_AES_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_AES_FORCE_RESET(); __HAL_RCC_AES_RELEASE_RESET(); } while (0)
 #elif defined(__HAL_RCC_CRYP1_CLK_ENABLE)
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_CRYP1_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_CRYP1_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_CRYP1_FORCE_RESET(); __HAL_RCC_CRYP1_RELEASE_RESET(); } while (0)
 #elif defined(__HAL_RCC_CRYP2_CLK_ENABLE)
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_CRYP2_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_CRYP2_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_CRYP2_FORCE_RESET(); __HAL_RCC_CRYP2_RELEASE_RESET(); } while (0)
 #else
#define HAL_AES_ENABLE_CLOCK()  __HAL_RCC_CRYP_CLK_ENABLE()
#define HAL_AES_DISABLE_CLOCK() __HAL_RCC_CRYP_CLK_DISABLE()
#define HAL_AES_RESET_CYCLE()   do { __HAL_RCC_CRYP_FORCE_RESET(); __HAL_RCC_CRYP_RELEASE_RESET(); } while (0)
 #endif /* STM32_AES_HAL_V2 */
#endif /* STM32_USES_SAES_INSTANCE */

#if defined(STM32_USES_SAES_INSTANCE) && defined(STM32U5)
/* STM32U5xx SHSI clock may take up to 2 HAL ticks (2ms) to enable */
#define SHSI_TICK_TIMEOUT	2
#endif

/*
 * struct stm32_aes_device - State of the STM32 AES/CRYP/SAES device
 *
 * @active_context - Currently active operation context or NULL if none
 * @mutex - Mutlithread access protection
 * @operation_refcount - Opened operations counter
 */
struct stm32_hal_aes_device {
  stm32_hal_aes_ctx_t *active_context;
  unsigned int operation_refcount;
#ifdef MBEDTLS_THREADING_C
  mbedtls_threading_mutex_t mutex;
#endif /* MBEDTLS_THREADING_C */
};

/* State of the STM32 device used for cipher/AEAD hardware acceleration */
static struct stm32_hal_aes_device stm32_hal_aes_device_state;

/*
 * Helper functions for the STM32 device hardware state management
 */

/* Lock mutex for AES device access */
static void stm32_hal_aes_device_lock(void)
{
#ifdef MBEDTLS_THREADING_C
  mbedtls_mutex_lock(&stm32_hal_aes_device_state.mutex);
#endif /* MBEDTLS_THREADING_C */
}

/* Unlock mutex for AES device access */
static void stm32_hal_aes_device_unlock(void)
{
#ifdef MBEDTLS_THREADING_C
  mbedtls_mutex_unlock(&stm32_hal_aes_device_state.mutex);
#endif /* MBEDTLS_THREADING_C */
}

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
/*
 * Increment the number of active operations.
 * Device access mutex must be locked when this function is called.
 * Return true if first operation, false otherwise
 */
static bool stm32_hal_aes_device_increment_refcount(void)
{
  if (stm32_hal_aes_device_state.operation_refcount == ~0)
  {
    while ( 1 )
    {
       /* Panic */
    }
  }

  stm32_hal_aes_device_state.operation_refcount++;

  return stm32_hal_aes_device_state.operation_refcount == 1;
}

/*
 * Decrement the number of active operations.
 * Device access mutex must be locked when this function is called.
 * Return true if last operation, false otherwise
 */
static bool stm32_hal_aes_device_decrement_refcount(void)
{
  if (stm32_hal_aes_device_state.operation_refcount == 0)
  {
    while ( 1 )
    {
       /* Panic */
    }
  }

  stm32_hal_aes_device_state.operation_refcount--;

  return stm32_hal_aes_device_state.operation_refcount == 0;
}
#endif /* STM32_HAL_PSA_PM_IS_SUPPORTED */

/*
 * Enable STM32 device clock
 * Device access mutex must be locked when this function is called.
 */
static STM32_HalStatusTypeDef stm32_hal_aes_device_enable_clock(void)
{
#if defined(STM32_AES_HAL_V2) && defined(USE_HAL_AES_CLK_ENABLE_MODEL) && \
    (USE_HAL_AES_CLK_ENABLE_MODEL == HAL_CLK_ENABLE_PERIPH_ONLY)
  /* Nothing to do, the HAL function takes care of the AES/SAES clock */
  return;
#endif

#ifdef STM32_USES_SAES_INSTANCE
#ifdef STM32U5
  uint32_t tick_start = HAL_GetTick();

  /* Ensure SHSI is enabled on STM32U5xx */
  ASSERT(__HAL_RCC_GET_FLAG(RCC_FLAG_HSIRDY) != 0);
  __HAL_RCC_SHSI_ENABLE();

  while (READ_BIT(RCC->CR, RCC_CR_SHSIRDY) == 0U)
  {
    if ((HAL_GetTick() - tick_start) > SHSI_TICK_TIMEOUT)
    {
      return STM32_HAL_ERROR;
    }
  }
#endif

  /* SAES needs the RNG clock */
  HAL_RNG_ENABLE_CLOCK();
#endif /* STM32_USES_SAES_INSTANCE */

  HAL_AES_ENABLE_CLOCK();

  return STM32_HAL_SUCCESS;
}

/*
 * Disable STM32 device clock
 * Device access mutex must be locked when this function is called.
 */
static void stm32_hal_aes_device_disable_clock(void)
{
#if defined(STM32_AES_HAL_V2) && defined(USE_HAL_AES_CLK_ENABLE_MODEL) && \
    (USE_HAL_AES_CLK_ENABLE_MODEL == HAL_CLK_ENABLE_PERIPH_ONLY)
  /* Nothing to do, the HAL function takes care of the AES/SAES clock */
  return;
#endif

  HAL_AES_DISABLE_CLOCK();

#ifdef STM32_USES_SAES_INSTANCE
  /* Intentionally not disabling the RNG clock */
#endif /* STM32_USES_SAES_INSTANCE */
}

#if !defined(STM32_AES_HAL_V2) && !defined(STM32_AES_HAL_V1_L4)

#if defined(STM32_USES_SAES_INSTANCE)
#ifdef SAES_FLAG_BUSY
#define STM32_HAL_SAES_BUSY_FLAG   SAES_FLAG_BUSY
#elif defined(CRYP_FLAG_BUSY)
#define STM32_HAL_SAES_BUSY_FLAG   CRYP_FLAG_BUSY
#else
#define STM32_HAL_SAES_BUSY_FLAG   AES_FLAG_BUSY
#endif
#endif /* STM32_USES_SAES_INSTANCE */

/*
 * Reset the AES engine
 * Device access mutex must be locked when this function is called.
 */
static STM32_HalStatusTypeDef reset_aes_instance(stm32_hal_aes_ctx_t *ctx)
{
#if defined(STM32_USES_SAES_INSTANCE)
#if defined(CRYP) || defined(CRYP1) || defined(CRYP2)
  SAES_TypeDef *instance = (SAES_TypeDef *)ctx->hal_handle.Instance;
#else
  AES_TypeDef *instance = ctx->hal_handle.Instance;
#endif
  const uint32_t busy_flag = STM32_HAL_SAES_BUSY_FLAG;
  unsigned int tick_start;
#elif defined(STM32N6)
  volatile int n;
#endif /* STM32_USES_SAES_INSTANCE */

  HAL_AES_RESET_CYCLE();

#if defined(STM32_USES_SAES_INSTANCE)
  /* Wait SAES synchronizes after a reset cycle */
  tick_start = HAL_GetTick();
  while ((instance->SR & busy_flag) != 0)
  {
    if (HAL_GetTick() - tick_start > 10000)
    {
      if ((instance->SR & busy_flag) == 0)
      {
	return STM32_HAL_SUCCESS;
      }
      return STM32_HAL_ERROR;
    }
  }
#else /* STM32_USES_SAES_INSTANCE */
  (void)ctx;
#if  defined(STM32N6)
  /* STM32N6 CRYP needs a few clock cycles after reset release */
  for (n = 10; n; n--)
  {
  }
#endif /* STM32N6 */
#endif /* STM32_USES_SAES_INSTANCE */

  return STM32_HAL_SUCCESS;
}

/* Helper functions for hardware context save/restore */

static void save_u32_regs(uint32_t *out, volatile uint32_t *in, size_t count)
{
  while (count--)
  {
    *(out++) = *(in++);
  }
}
static void restore_u32_regs(volatile uint32_t *out, uint32_t *in, size_t count)
{
  while (count--)
  {
    *(out++) = *(in++);
  }
}
#endif /* !STM32_AES_HAL_V2 && !STM32_AES_HAL_V1_L4 */

#ifdef STM32_AES_HAL_V2

static void stm32_hal_aes_save_context_hal2(stm32_hal_aes_ctx_t *ctx)
{
  ctx->hal_handle.global_state = HAL_AES_STATE_SUSPENDED;
  HAL_AES_SaveContext(&ctx->hal_handle, &ctx->hw_ctx);
}

static STM32_HalStatusTypeDef stm32_hal_aes_restore_context_hal2(stm32_hal_aes_ctx_t *ctx)
{
  AES_TypeDef *aes_instance = (AES_TypeDef *)(uint32_t)ctx->hal_handle.instance;

  HAL_AES_RestoreContext(&ctx->hal_handle, &ctx->hw_ctx);

  /*
   * HAL save/restore stores CR with AES disabled. Polling tag generation APIs
   * expect the peripheral to be enabled before waiting on CCF.
   */
  aes_instance->CR |= AES_CR_EN;

  /*
   * HAL_AES_RestoreContext() restores a suspended state intended for
   * HAL_AES_Resume() flows. In this middleware path, next steps use polling
   * HAL_AES_Encrypt()/HAL_AES_Decrypt() APIs that require IDLE state.
   */
  ctx->hal_handle.global_state = HAL_AES_STATE_IDLE;

  return STM32_HAL_SUCCESS;
}

#elif defined(STM32_AES_HAL_V1_L4)

static void stm32_hal_aes_save_context_l4(stm32_hal_aes_ctx_t *ctx)
{
  HAL_CRYPEx_Read_ControlRegister(&ctx->hal_handle, (uint8_t *)&ctx->hw_ctx.cr);
  /* Keep only context-carrying CR fields and drop transient control/status bits */
  ctx->hw_ctx.cr &= (AES_CR_DATATYPE | AES_CR_MODE | AES_CR_CHMOD
#if defined(AES_CR_GCMPH)
                     | AES_CR_GCMPH
#endif
#if defined(AES_CR_KEYSIZE)
                     | AES_CR_KEYSIZE
#endif
#if defined(AES_CR_NPBLB)
                     | AES_CR_NPBLB
#endif
                    );
  if (ctx->algo_id != STM32_HAL_ALG_AES_ECB)
  {
    HAL_CRYPEx_Read_IVRegisters(&ctx->hal_handle, (uint8_t *)ctx->hw_ctx.iv);
  }
  if ((ctx->algo_id == STM32_HAL_ALG_AES_CCM) || (ctx->algo_id == STM32_HAL_ALG_AES_GCM))
  {
    HAL_CRYPEx_Read_SuspendRegisters(&ctx->hal_handle, (uint8_t *)ctx->hw_ctx.suspend);
  }
}

static STM32_HalStatusTypeDef stm32_hal_aes_restore_context_l4(stm32_hal_aes_ctx_t *ctx)
{
  uint32_t key_size_id;
  uint32_t base_cr;
  uint32_t cr;
  STM32_HalStatusTypeDef status;

  /* Restore state with instance disabled to wipe possibly loaded CCM/GCM state */
  base_cr = ctx->hw_ctx.cr & ~AES_CR_EN;
  HAL_CRYPEx_Write_ControlRegister(&ctx->hal_handle, (uint8_t *)&base_cr);

  status = stm32_hal_aes_key_size_id(ctx->key_byte_size, &key_size_id);
  ASSERT(status == STM32_HAL_SUCCESS);
  HAL_CRYPEx_Write_KeyRegisters(&ctx->hal_handle, (uint8_t *)ctx->key, key_size_id);

  if (ctx->algo_id != STM32_HAL_ALG_AES_ECB)
  {
    HAL_CRYPEx_Write_IVRegisters(&ctx->hal_handle, (uint8_t *)ctx->hw_ctx.iv);
  }
  if ((ctx->algo_id == STM32_HAL_ALG_AES_CCM) || (ctx->algo_id == STM32_HAL_ALG_AES_GCM))
  {
    HAL_CRYPEx_Write_SuspendRegisters(&ctx->hal_handle, (uint8_t *)ctx->hw_ctx.suspend);
  }

  /* Restore persistent CR context and re-enable for next processing step. */
  cr = base_cr | AES_CR_EN;
  HAL_CRYPEx_Write_ControlRegister(&ctx->hal_handle, (uint8_t *)&cr);

  return STM32_HAL_SUCCESS;
}

#elif defined(STM32_USES_AES_INSTANCE) || defined(STM32_USES_SAES_INSTANCE)

static void stm32_hal_aes_save_context_aes_saes(stm32_hal_aes_ctx_t *ctx)
{
#if defined(CRYP) || defined(CRYP1) || defined(CRYP2)
  SAES_TypeDef *instance = (SAES_TypeDef *)ctx->hal_handle.Instance;
#else
  AES_TypeDef *instance = ctx->hal_handle.Instance;
#endif

  ctx->hw_ctx.cr = instance->CR;

  ctx->hw_ctx.iv[0] = instance->IVR3;
  ctx->hw_ctx.iv[1] = instance->IVR2;
  ctx->hw_ctx.iv[2] = instance->IVR1;
  ctx->hw_ctx.iv[3] = instance->IVR0;

  if ((ctx->algo_id == STM32_HAL_ALG_AES_CCM) || (ctx->algo_id == STM32_HAL_ALG_AES_GCM))
  {
    /* Previous operation step was completed hence CCM/GCM can be safely read straight */
    ASSERT((instance->SR & CRYP_FLAG_CCF) == 0);

#ifdef AES_SUSP0_SUSP
    save_u32_regs(ctx->hw_ctx.suspend, &instance->SUSP0, 8);
#else
    save_u32_regs(ctx->hw_ctx.suspend, &instance->SUSP0R, 8);
#endif
  }
}

static STM32_HalStatusTypeDef stm32_hal_aes_restore_context_aes_saes(stm32_hal_aes_ctx_t *ctx)
{
#if defined(CRYP) || defined(CRYP1) || defined(CRYP2)
  SAES_TypeDef *instance = (SAES_TypeDef *)ctx->hal_handle.Instance;
#else
  AES_TypeDef *instance = ctx->hal_handle.Instance;
#endif

  if ((ctx->algo_id == STM32_HAL_ALG_AES_CCM) || (ctx->algo_id == STM32_HAL_ALG_AES_GCM))
  {
    /* Require hardware context to be wiped for GCM/CCM context transition */
    if (reset_aes_instance(ctx) != STM32_HAL_SUCCESS)
    {
      return STM32_HAL_ERROR;
    }

    /* Previous operation step was completed hence CCM/GCM can be safely read straight */
    ASSERT((instance->SR & CRYP_FLAG_CCF) == 0);

    /* Restore state with instance disabled to wipe possibly loaded CCM/GCM state */
#ifdef AES_CR_EN
    instance->CR = ctx->hw_ctx.cr & ~AES_CR_EN;
#else
    instance->CR = ctx->hw_ctx.cr & ~SAES_CR_EN;
#endif

#ifdef AES_SUSP0_SUSP
    restore_u32_regs(&instance->SUSP0, ctx->hw_ctx.suspend, 8);
#else
    restore_u32_regs(&instance->SUSP0R, ctx->hw_ctx.suspend, 8);
#endif

    if (ctx->key_byte_size == 32)
    {
      instance->KEYR7 = ctx->key[0];
      instance->KEYR6 = ctx->key[1];
      instance->KEYR5 = ctx->key[2];
      instance->KEYR4 = ctx->key[3];
      instance->KEYR3 = ctx->key[4];
      instance->KEYR2 = ctx->key[5];
      instance->KEYR1 = ctx->key[6];
      instance->KEYR0 = ctx->key[7];
    }
    else if (ctx->key_byte_size == 24)
    {
      instance->KEYR5 = ctx->key[0];
      instance->KEYR4 = ctx->key[1];
      instance->KEYR3 = ctx->key[2];
      instance->KEYR2 = ctx->key[3];
      instance->KEYR1 = ctx->key[4];
      instance->KEYR0 = ctx->key[5];
    }
    else
    {
      instance->KEYR3 = ctx->key[0];
      instance->KEYR2 = ctx->key[1];
      instance->KEYR1 = ctx->key[2];
      instance->KEYR0 = ctx->key[3];
    }

    instance->IVR3 = ctx->hw_ctx.iv[0];
    instance->IVR2 = ctx->hw_ctx.iv[1];
    instance->IVR1 = ctx->hw_ctx.iv[2];
    instance->IVR0 = ctx->hw_ctx.iv[3];

    instance->CR = ctx->hw_ctx.cr;
  }
  else
  {
    /* Disable instance they may be left enabme from a CCM/GCM operation */
    __HAL_CRYP_DISABLE(&ctx->hal_handle);

    ctx->hal_handle.Init.pInitVect = ctx->hw_ctx.iv;
    (void)HAL_CRYP_Init(&ctx->hal_handle);
  }

  return STM32_HAL_SUCCESS;
}

#elif defined(STM32_USES_CRYP_INSTANCE)

static void stm32_hal_aes_save_context_cryp(stm32_hal_aes_ctx_t *ctx)
{
  CRYP_TypeDef *instance = (CRYP_TypeDef *)ctx->hal_handle.Instance;

  /* Previous operation step was completed hence CCM/GCM can be safely read straight */
  ASSERT((instance->SR & (CRYP_FLAG_IFEM | CRYP_FLAG_OFNE)) == CRYP_FLAG_IFEM);

  ctx->hw_ctx.cr = instance->CR;

  save_u32_regs(ctx->hw_ctx.iv, &instance->IV0LR, 4);

  if ((ctx->algo_id == STM32_HAL_ALG_AES_GCM) || (ctx->algo_id == STM32_HAL_ALG_AES_CCM))
  {
    /*
     * Suspending GCM state on a CRYP instance requires the BUSY flag is cleared.
     * 1000 clock cycles should cover all needs to track an unexpected hardware issue.
     */
    if (ctx->algo_id == STM32_HAL_ALG_AES_GCM)
    {
      unsigned int tick_start = HAL_GetTick();

      while ((instance->SR & CRYP_FLAG_BUSY) != 0)
      {
        if (HAL_GetTick() - tick_start > 1000)
        {
          ctx->context_suspend_failed = true;
          return;
        }
      }
    }
    save_u32_regs(ctx->hw_ctx.suspend, &instance->CSGCMCCM0R, 8);
    if (ctx->algo_id == STM32_HAL_ALG_AES_GCM)
    {
      save_u32_regs(&ctx->hw_ctx.suspend[8], &instance->CSGCM0R, 8);
    }
  }
}

static STM32_HalStatusTypeDef stm32_hal_aes_restore_context_cryp(stm32_hal_aes_ctx_t *ctx)
{
  CRYP_TypeDef *instance = (CRYP_TypeDef *)ctx->hal_handle.Instance;

  __HAL_CRYP_DISABLE(&ctx->hal_handle);

  if ((ctx->algo_id == STM32_HAL_ALG_AES_ECB) || (ctx->algo_id == STM32_HAL_ALG_AES_CBC) ||
      (ctx->algo_id == STM32_HAL_ALG_AES_CTR))
  {
    /* Force reload of Key/IV */
    ctx->hal_handle.KeyIVConfig = 0;
    ctx->hal_handle.Init.pInitVect = ctx->hw_ctx.iv;
  }
  else
  {
    volatile uint32_t *key_ptr = &instance->K0LR;

    /* Require hardware context to be wiped for GCM/CCM context transition */
    if (reset_aes_instance(ctx) != STM32_HAL_SUCCESS)
    {
      return STM32_HAL_ERROR;
    }

    instance->CR = ctx->hw_ctx.cr & ~CRYP_CR_CRYPEN;

    restore_u32_regs(&instance->CSGCMCCM0R, ctx->hw_ctx.suspend, 8);
    if (ctx->algo_id == STM32_HAL_ALG_AES_GCM)
    {
      restore_u32_regs(&instance->CSGCM0R, &ctx->hw_ctx.suspend[8], 8);
    }

    restore_u32_regs(key_ptr + 8 - (ctx->key_byte_size / sizeof(uint32_t)),
                     ctx->key, ctx->key_byte_size / sizeof(uint32_t));

    restore_u32_regs(&instance->IV0LR, ctx->hw_ctx.iv, 4);
  }

  instance->CR = ctx->hw_ctx.cr;

  return STM32_HAL_SUCCESS;
}

#endif /* STM32_AES_HAL_V2 */

/*
 * Save STM32 device hardware state from an AES operation context.
 * Device access mutex must be locked when this function is called.
 */
static void stm32_hal_aes_device_save_context(stm32_hal_aes_ctx_t *ctx)
{
#ifdef STM32_AES_HAL_V2
  stm32_hal_aes_save_context_hal2(ctx);
#elif defined(STM32_AES_HAL_V1_L4)
  stm32_hal_aes_save_context_l4(ctx);
#elif defined(STM32_USES_AES_INSTANCE) || defined(STM32_USES_SAES_INSTANCE)
  stm32_hal_aes_save_context_aes_saes(ctx);
#elif defined(STM32_USES_CRYP_INSTANCE)
  stm32_hal_aes_save_context_cryp(ctx);
#endif /* STM32_AES_HAL_V2 */
}

/*
 * Restore STM32 device hardware state from an AES operation context.
 * Device access mutex must be locked when this function is called.
 */
static STM32_HalStatusTypeDef stm32_hal_aes_device_restore_context(stm32_hal_aes_ctx_t *ctx)
{
#ifdef STM32_AES_HAL_V2
  return stm32_hal_aes_restore_context_hal2(ctx);
#elif defined(STM32_AES_HAL_V1_L4)
  return stm32_hal_aes_restore_context_l4(ctx);
#elif defined(STM32_USES_AES_INSTANCE) || defined(STM32_USES_SAES_INSTANCE)
  return stm32_hal_aes_restore_context_aes_saes(ctx);
#elif defined(STM32_USES_CRYP_INSTANCE)
  return stm32_hal_aes_restore_context_cryp(ctx);
#endif /* STM32_AES_HAL_V2 */
}

/*
 * Load STM32 device hardware state from an AES operation context.
 * If there was a active operation, save STM32 AES device hardware state
 * in that context before. The new operation context becomes the active one.
 * Device access mutex must be locked when this function is called.
 */
static STM32_HalStatusTypeDef stm32_hal_aes_device_load_context(stm32_hal_aes_ctx_t *ctx)
{
#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
  if (ctx != stm32_hal_aes_device_state.active_context)
  {
    if (stm32_hal_aes_device_state.active_context != NULL)
    {
      stm32_hal_aes_device_save_context(stm32_hal_aes_device_state.active_context);
    }

    stm32_hal_aes_device_restore_context(ctx);
    stm32_hal_aes_device_state.active_context = ctx;
  }
#else
  if (stm32_hal_aes_device_enable_clock() != STM32_HAL_SUCCESS)
  {
    return STM32_HAL_ERROR;
  }
  stm32_hal_aes_device_restore_context(ctx);
#endif /* STM32_HAL_PSA_PM_IS_SUPPORTED */

  return STM32_HAL_SUCCESS;
}

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
/*
 * Save the device hardware context for the active context.
 * Device access mutex must be locked when this function is called.
 */
static void stm32_hal_aes_device_save_active_context(void)
{
  if (stm32_hal_aes_device_state.active_context != NULL)
  {
    stm32_hal_aes_device_save_context(stm32_hal_aes_device_state.active_context);
    stm32_hal_aes_device_state.active_context = NULL;
  }
}

/* Set @p ctx as the active context */
static void stm32_hal_aes_device_set_active_context(stm32_hal_aes_ctx_t *ctx)
{
  ASSERT(stm32_hal_aes_device_state.active_context == NULL);
  stm32_hal_aes_device_state.active_context = ctx;
}

/* Context @p ctx is released and cannot be active */
static void stm32_hal_aes_device_context_released(stm32_hal_aes_ctx_t *ctx)
{
  if (stm32_hal_aes_device_state.active_context == ctx)
  {
    stm32_hal_aes_device_state.active_context = NULL;
  }
}
#endif /* STM32_HAL_PSA_PM_IS_SUPPORTED */

/*
 * Device hardware context managment functions,
 * including HAL initialization/de-initialization.
 */

static STM32_HalStatusTypeDef stm32_hal_aes_init(stm32_hal_aes_ctx_t *ctx)
{
  ASSERT(ctx != NULL);

  memset(&ctx->hal_handle, 0, sizeof(ctx->hal_handle));

#ifdef STM32_AES_HAL_V2
  if (HAL_AES_Init(&ctx->hal_handle, HAL_AES_DEVICE) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
#else /* STM32_AES_HAL_V2 */
  /* Only set the instance, HAL will be initialized when configured */
  ctx->hal_handle.Instance = HAL_AES_DEVICE;
#if !defined(STM32_AES_HAL_V1_L4)

  if ((ctx->algo_id == STM32_HAL_ALG_AES_CCM) || (ctx->algo_id == STM32_HAL_ALG_AES_GCM))
  {
    if (reset_aes_instance(ctx) != STM32_HAL_SUCCESS)
    {
      return STM32_HAL_ERROR;
    }
  }

  if (HAL_CRYP_Init(&ctx->hal_handle) != HAL_OK)
  {
    return STM32_HAL_ERROR;
  }
#endif /* !STM32_AES_HAL_V1_L4 */
#endif /* STM32_AES_HAL_V2 */

  return STM32_HAL_SUCCESS;
}

static void stm32_hal_aes_deinit(stm32_hal_aes_ctx_t *ctx)
{
#ifdef STM32_AES_HAL_V2
  HAL_AES_DeInit(&ctx->hal_handle);
#elif !defined(STM32_AES_HAL_V1_L4)
  /* Intentionally discard error */
  (void)HAL_CRYP_DeInit(&ctx->hal_handle);
#endif /* STM32_AES_HAL_V2 */
}

STM32_HalStatusTypeDef stm32_hal_aes_get_hal_hw(stm32_hal_aes_ctx_t *ctx,
                                                stm32_hal_aes_hal_config_func_t config_fn)
{
  STM32_HalStatusTypeDef status;

  if (ctx->hal_initialized)
  {
#ifdef STM32_USES_CRYP_INSTANCE
    if (ctx->context_suspend_failed)
    {
      return STM32_HAL_ERROR;
    }
#endif

    if (!ctx->one_shot)
    {
      stm32_hal_aes_device_lock();
      stm32_hal_aes_device_load_context(ctx);
    }

    return STM32_HAL_SUCCESS;
  }

  stm32_hal_aes_device_lock();

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
  if (stm32_hal_aes_device_increment_refcount())
  {
    if (stm32_hal_aes_device_enable_clock() != STM32_HAL_SUCCESS)
    {
      status = STM32_HAL_ERROR;
      goto exit;
    }
  }

  /*
   * We're about to possibly access the hardware device.
   * The current hardware state need to be saved in the active context.
   */
  stm32_hal_aes_device_save_active_context();
#else
  if (stm32_hal_aes_device_enable_clock() != STM32_HAL_SUCCESS)
  {
    status = STM32_HAL_ERROR;
    goto exit;
  }
#endif /* STM32_HAL_PSA_PM_IS_SUPPORTED */

  status = stm32_hal_aes_init(ctx);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }
  ctx->hal_initialized = true;

  status = config_fn(ctx);
  if (status != STM32_HAL_SUCCESS)
  {
    goto exit;
  }

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
  stm32_hal_aes_device_set_active_context(ctx);
#endif

exit:
  if (status != STM32_HAL_SUCCESS)
  {
    if (ctx->hal_initialized)
    {
      stm32_hal_aes_deinit(ctx);
    }

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
    if (stm32_hal_aes_device_decrement_refcount())
    {
      stm32_hal_aes_device_disable_clock();
    }
#else
    stm32_hal_aes_device_disable_clock();
#endif

    ctx->hal_initialized = false;

    stm32_hal_aes_device_unlock();
  }

  return status;
}

void stm32_hal_aes_put_hal_hw(stm32_hal_aes_ctx_t *ctx)
{
  if (!ctx->one_shot)
  {
#if !defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
    stm32_hal_aes_device_save_context(ctx);
    stm32_hal_aes_device_disable_clock();
#endif

    stm32_hal_aes_device_unlock();
  }
}

void stm32_hal_aes_release_hal_hw(stm32_hal_aes_ctx_t *ctx)
{
  if (ctx->hal_initialized)
  {
    if (!ctx->one_shot)
    {
      stm32_hal_aes_device_lock();

      stm32_hal_aes_device_load_context(ctx);
    }

    stm32_hal_aes_deinit(ctx);

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
    stm32_hal_aes_device_context_released(ctx);

    if (stm32_hal_aes_device_decrement_refcount())
    {
      stm32_hal_aes_device_disable_clock();
    }
#else
    stm32_hal_aes_device_disable_clock();
#endif

    stm32_hal_aes_device_unlock();

    ctx->hal_initialized = false;
  }
}

/*
 * Device init/suspend/resume functions
 */

STM32_HalStatusTypeDef STM32_HalAesDeviceInit(void)
{
#if defined(MBEDTLS_THREADING_C)
  mbedtls_mutex_init(&stm32_hal_aes_device_state.mutex);
#endif

  return STM32_HAL_SUCCESS;
}

#if defined(STM32_HAL_PSA_PM_IS_SUPPORTED)
STM32_HalStatusTypeDef STM32_HalAesDeviceSuspend(void)
{
  if (stm32_hal_aes_device_state.active_context != NULL)
  {
    stm32_hal_aes_device_save_context(stm32_hal_aes_device_state.active_context);
  }

  stm32_hal_aes_device_disable_clock();

  return STM32_HAL_SUCCESS;
}

STM32_HalStatusTypeDef STM32_HalAesDeviceResume(void)
{
  if (stm32_hal_aes_device_state.operation_refcount != 0)
  {
    if (stm32_hal_aes_device_enable_clock() != STM32_HAL_SUCCESS)
    {
      return STM32_HAL_ERROR;
    }

    if (stm32_hal_aes_device_state.active_context != NULL)
    {
      stm32_hal_aes_device_restore_context(stm32_hal_aes_device_state.active_context);
    }
  }

  return STM32_HAL_SUCCESS;
}
#endif /* STM32_HAL_PSA_PM_IS_SUPPORTED */
