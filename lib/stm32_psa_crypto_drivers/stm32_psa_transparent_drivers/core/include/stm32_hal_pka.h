/**
  ******************************************************************************
  * @file    stm32_hal_pka.h
  * @brief   Header for stm32 hal pka module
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
#ifndef STM32_HAL_PKA_H
#define STM32_HAL_PKA_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal_core_config.h"
#include "stm32_hal_ec.h"
#include "stm32_hal_types.h"
#include "stm32_soc_hal.h"

#include <stdbool.h>

#define ST_ECDSA_TIMEOUT    5000U
#define ST_ECDH_TIMEOUT     5000U

typedef struct stm32_hal_pka_ctx_t
{
#ifdef STM32_PKA_HAL_V2
  hal_pka_handle_t hal_handle;
#else
  PKA_HandleTypeDef hal_handle;
#endif /* STM32_PKA_HAL_V2 */
  bool hal_initialized;
  bool hw_was_used;             /* Debug helper, set when STM32 HW was used */
} stm32_hal_pka_ctx_t;

/* Private functions----------------------------------------------------------*/

#ifdef STM32_HAL_PKA_DRIVER_ENABLED
STM32_HalStatusTypeDef stm32_hal_pka_get_hal_hw(stm32_hal_pka_ctx_t *ctx);
void stm32_hal_pka_put_hal_hw(void);
void stm32_hal_pka_release_hal_hw(stm32_hal_pka_ctx_t *ctx);

STM32_HalStatusTypeDef stm32_hal_pka_reset_internal_ram(stm32_hal_pka_ctx_t *ctx);

STM32_HalStatusTypeDef hal_ec_public_key_valid(stm32_hal_pka_ctx_t *ctx,
                                               const STM32_HalEcParamTypeDef *ec_param,
                                               const uint8_t *public_key_binary,
                                               size_t public_key_length);
#endif /* STM32_HAL_PKA_DRIVER_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_PKA_H */
