/**
  ******************************************************************************
  * @file    stm32_hal_aes_private.h
  * @author  MCD Application Team
  * @brief   Header for stm32_hal_aes.c module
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
#ifndef STM32_HAL_PRIVATE_H
#define STM32_HAL_PRIVATE_H

#include "stm32_hal_core_config.h"
#include "stm32_soc_hal.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef STM32_STRINGIFY
#define _STM32_STRINGIFY(msg) #msg
#define STM32_STRINGIFY(msg)  _STM32_STRINGIFY(msg)
#endif /* STM32_STRINGIFY */

#if !defined(ASSERT)
 #if !defined(NDEBUG)
 /* Trap CPU upon unsatisfied condition */
#define ASSERT(cond) ({                           \
    if (!(cond))                                  \
    {                                             \
      printf("%s:%u %s(): asserting \"%s\"",      \
            __FILE__, __LINE__, __func__, STM32_STRINGIFY(cond)); \
      do { } while (1);                           \
     }                                            \
  })
 #else
#define ASSERT(cond) ({ do { } while (0); })
#endif /* !NDEBUG */
#endif /* !ASSERT */

/* Helper macros */
#define STM32_MIN(a, b) ((a) > (b) ? (b) : (a))
#define STM32_ROUND_DOWN(value, align) (((value) / (align)) * (align))
#define STM32_ROUND_UP(value, align) ((((value) + (align) - 1) / (align)) * (align))

/* Helper typedef stm32_hal_status_t for HAL return values  */
#if defined(HAL_VERSION_MAIN) && (HAL_VERSION_MAIN == 2)
typedef hal_status_t      stm32_hal_status_t;
#else
typedef HAL_StatusTypeDef stm32_hal_status_t;
#endif /* HAL_VERSION_MAIN == 2 */

/* Round up size argument with a 32bit granule, return UINT32_MAX if overflow 32bit value range */
static inline uint32_t stm32_roundup_overflow_32b(size_t size)
{
  if (((uint64_t)size + sizeof(uint32_t) - 1) > UINT32_MAX)
  {
    return UINT32_MAX;
  }

  return STM32_ROUND_UP(size, sizeof(uint32_t));
}

#ifdef __cplusplus
}
#endif

#endif /* STM32_HAL_PRIVATE_H */

