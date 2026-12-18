/**
  **********************************************************************************************************************
  * @file    stm32c5xx_ll_dbgmcu.h
  * @brief   Header file of LL DBGMCU module.
  **********************************************************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  **********************************************************************************************************************
  */

/* Define to prevent recursive inclusion -----------------------------------------------------------------------------*/
#ifndef STM32C5XX_LL_DBGMCU_H
#define STM32C5XX_LL_DBGMCU_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ----------------------------------------------------------------------------------------------------------*/
#include "stm32c5xx.h"

/** @addtogroup STM32C5xx_LL_Driver
  * @{
  */

#if defined (DBGMCU)
/** @defgroup LL_DBGMCU LL DBGMCU
  * @{
  */

/* Private constants -------------------------------------------------------------------------------------------------*/
/* Exported constants ------------------------------------------------------------------------------------------------*/

/** @defgroup DBGMCU_LL_Exported_Constants LL DBGMCU Constants
  * @{
  */

/** @defgroup DBGMCU_DEV_ID DBGMCU Device ID definition
  * @{
  */
#define LL_DBGMCU_DEV_ID_C53X_C542 0x044FU /*!< STM32C5 series device STM32C53x/542 */
#define LL_DBGMCU_DEV_ID_C55X_C562 0x044EU /*!< STM32C5 series device STM32C55x/562 */
#define LL_DBGMCU_DEV_ID_C59X_C5A3 0x045AU /*!< STM32C5 series device STM32C59x/5A3 */
#define LL_DBGMCU_DEV_ID_C5J1_C5K1 0x045CU /*!< STM32C5 series device STM32C5J1/5K1 */
#define LL_DBGMCU_DEV_ID_C5P1_C5Q1 0x045EU /*!< STM32C5 series device STM32C5P1/5Q1 */
/**
  * @}
  */

/** @defgroup DBGMCU_REV_ID DBGMCU Device revision ID definition
  * @{
  */
#define LL_DBGMCU_REV_ID_A 0x1000U /*!< STM32C5 device revision A */
#define LL_DBGMCU_REV_ID_Z 0x1001U /*!< STM32C5 device revision Z */
#define LL_DBGMCU_REV_ID_Y 0x1003U /*!< STM32C5 device revision Y */
/**
  * @}
  */

/** @defgroup DBGMCU_DEBUG_LOW_POWER_MODE DBGMCU Debug during low power mode
  * @{
  */
#define LL_DBGMCU_SLEEP_MODE_DEBUG   DBGMCU_CR_DBG_SLEEP    /*!< Debug during Sleep mode   */
#define LL_DBGMCU_STOP_MODE_DEBUG    DBGMCU_CR_DBG_STOP     /*!< Debug during Stop mode    */
#define LL_DBGMCU_STANDBY_MODE_DEBUG DBGMCU_CR_DBG_STANDBY  /*!< Debug during Standby mode */
#define LL_DBGMCU_LP_MODE_DEBUG_ALL  (DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP  | \
                                      DBGMCU_CR_DBG_STANDBY)
/*!< Debug during Low power mode
 (Sleep, Stop and Standby modes) */
/**
  * @}
  */

/** @defgroup SYSTEM_LL_EC_TRACE_PORT_ACTIVATION DBGMCU Trace port activation
  * @{
  */
#define LL_DBGMCU_TRACE_DISABLE           0x0UL              /*!< Disable the trace port and clock */
#define LL_DBGMCU_TRACE_ENABLE            DBGMCU_CR_TRACE_EN /*!< Enable the trace port and clock  */
/**
  * @}
  */

/** @defgroup SYSTEM_LL_EC_TRACE_PIN DBGMCU Trace pin assignment
  * @{
  */
#define LL_DBGMCU_TRACE_PIN_DISABLE       0x0UL                /*!< Enable the trace pin  */
#define LL_DBGMCU_TRACE_PIN_ENABLE        DBGMCU_CR_TRACE_IOEN /*!< Disable the trace pin */
/**
  * @}
  */

/** @defgroup SYSTEM_LL_EC_TRACE_PIN_MODE DBGMCU Trace pin mode value
  * @{
  */
#define LL_DBGMCU_TRACE_ASYNCH             0x0UL                  /*!< TRACE pin mode for Asynchronous Mode                           */
#define LL_DBGMCU_TRACE_SYNCH_SIZE1        DBGMCU_CR_TRACE_MODE_0 /*!< TRACE pin mode for Synchronous Mode with a TRACEDATA size of 1 */
#define LL_DBGMCU_TRACE_SYNCH_SIZE2        DBGMCU_CR_TRACE_MODE_1 /*!< TRACE pin mode for Synchronous Mode with a TRACEDATA size of 2 */
#define LL_DBGMCU_TRACE_SYNCH_SIZE4        DBGMCU_CR_TRACE_MODE   /*!< TRACE pin mode for Synchronous Mode with a TRACEDATA size of 4 */
/**
  * @}
  */

/** @defgroup DBGMCU_LL_EC_APB1_GRP1_STOP_IP DBGMCU APB1_GRP1 STOP IP
  * @{
  */
#define LL_DBGMCU_TIM2_STOP      DBGMCU_APB1LFZR_DBG_TIM2_STOP  /*!< The counter clock of TIM2 is stopped when the core is in debug mode              */
#if defined(TIM3)
#define LL_DBGMCU_TIM3_STOP      DBGMCU_APB1LFZR_DBG_TIM3_STOP  /*!< The counter clock of TIM3 is stopped when the core is in debug mode              */
#endif /* TIM3 */
#if defined(TIM4)
#define LL_DBGMCU_TIM4_STOP      DBGMCU_APB1LFZR_DBG_TIM4_STOP  /*!< The counter clock of TIM4 is stopped when the core is in debug mode              */
#endif /* TIM4 */
#if defined(TIM5)
#define LL_DBGMCU_TIM5_STOP      DBGMCU_APB1LFZR_DBG_TIM5_STOP  /*!< The counter clock of TIM5 is stopped when the core is in debug mode              */
#endif /* TIM5 */
#define LL_DBGMCU_TIM6_STOP      DBGMCU_APB1LFZR_DBG_TIM6_STOP  /*!< The counter clock of TIM6 is stopped when the core is in debug mode              */
#define LL_DBGMCU_TIM7_STOP      DBGMCU_APB1LFZR_DBG_TIM7_STOP  /*!< The counter clock of TIM7 is stopped when the core is in debug mode              */
#define LL_DBGMCU_TIM12_STOP     DBGMCU_APB1LFZR_DBG_TIM12_STOP /*!< The counter clock of TIM12 is stopped when the core is in debug mode             */
#define LL_DBGMCU_WWDG_STOP      DBGMCU_APB1LFZR_DBG_WWDG_STOP  /*!< The window watchdog counter clock is stopped when the core is in debug mode      */
#define LL_DBGMCU_IWDG_STOP      DBGMCU_APB1LFZR_DBG_IWDG_STOP  /*!< The independent watchdog counter clock is stopped when the core is in debug mode */
#define LL_DBGMCU_I2C1_STOP      DBGMCU_APB1LFZR_DBG_I2C1_STOP  /*!< The I2C1 SMBUS timeout is frozen while the core is in debug mode                 */
#if defined(I2C2)
#define LL_DBGMCU_I2C2_STOP      DBGMCU_APB1LFZR_DBG_I2C2_STOP  /*!< The I2C2 SMBUS timeout is frozen  while the core is in debug mode                */
#endif /* I2C2 */
#define LL_DBGMCU_I3C1_STOP      DBGMCU_APB1LFZR_DBG_I3C1_STOP  /*!< The I3C1 timeout is frozen while the core is in debug mode                       */
/**
  * @}
  */

/** @defgroup DBGMCU_LL_EC_APB2_GRP1_STOP_IP DBGMCU APB2_GRP1 STOP IP
  * @{
  */
#define LL_DBGMCU_TIM1_STOP      DBGMCU_APB2FZR_DBG_TIM1_STOP    /*!< The counter clock of TIM1 is stopped when the core is in debug mode   */
#define LL_DBGMCU_TIM8_STOP      DBGMCU_APB2FZR_DBG_TIM8_STOP    /*!< The counter clock of TIM8 is stopped when the core is in debug mode   */
#define LL_DBGMCU_TIM15_STOP     DBGMCU_APB2FZR_DBG_TIM15_STOP   /*!< The counter clock of TIM15 is stopped when the core is in debug mode  */
#if defined(TIM16)
#define LL_DBGMCU_TIM16_STOP     DBGMCU_APB2FZR_DBG_TIM16_STOP   /*!< The counter clock of TIM16 is stopped when the core is in debug mode  */
#endif /* TIM16 */
#if defined(TIM17)
#define LL_DBGMCU_TIM17_STOP     DBGMCU_APB2FZR_DBG_TIM17_STOP   /*!< The counter clock of TIM17 is stopped when the core is in debug mode  */
#endif /* TIM17 */
#if defined(TIM20)
#define LL_DBGMCU_TIM20_STOP     DBGMCU_APB2FZR_DBG_TIM20_STOP   /*!< The counter clock of TIM20 is stopped when the core is in debug mode  */
#endif /* TIM20 */
/**
  * @}
  */

/** @defgroup DBGMCU_LL_EC_APB3_GRP1_STOP_IP DBGMCU APB3_GRP1 STOP IP
  * @{
  */
#if defined(LPTIM1)
#define LL_DBGMCU_LPTIM1_STOP    DBGMCU_APB3FZR_DBG_LPTIM1_STOP  /*!< The counter clock of LPTIM1 is stopped when the core is in debug mode */
#endif /* LPTIM1 */
#define LL_DBGMCU_RTC_STOP       DBGMCU_APB3FZR_DBG_RTC_STOP     /*!< The counter clock of RTC is stopped when the core is in debug mode    */
/**
  * @}
  */

/** @defgroup DBGMCU_LL_EC_AHB1_GRP1_STOP_IP DBGMCU AHB1_GRP1 STOP IP
  * @{
  */
#define LL_DBGMCU_LPDMA1_CH0_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_0_STOP  /*!< The counter clock of LPDMA1 channel 0 is stopped when the core is in debug mode */
#define LL_DBGMCU_LPDMA1_CH1_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_1_STOP  /*!< The counter clock of LPDMA1 channel 1 is stopped when the core is in debug mode */
#define LL_DBGMCU_LPDMA1_CH2_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_2_STOP  /*!< The counter clock of LPDMA1 channel 2 is stopped when the core is in debug mode */
#define LL_DBGMCU_LPDMA1_CH3_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_3_STOP  /*!< The counter clock of LPDMA1 channel 3 is stopped when the core is in debug mode */
#if defined(LPDMA1_CH4)
#define LL_DBGMCU_LPDMA1_CH4_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_4_STOP  /*!< The counter clock of LPDMA1 channel 4 is stopped when the core is in debug mode */
#endif /* LPDMA1_CH4 */
#if defined(LPDMA1_CH5)
#define LL_DBGMCU_LPDMA1_CH5_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_5_STOP  /*!< The counter clock of LPDMA1 channel 5 is stopped when the core is in debug mode */
#endif /* LPDMA1_CH5 */
#if defined(LPDMA1_CH6)
#define LL_DBGMCU_LPDMA1_CH6_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_6_STOP  /*!< The counter clock of LPDMA1 channel 6 is stopped when the core is in debug mode */
#endif /* LPDMA1_CH6 */
#if defined(LPDMA1_CH7)
#define LL_DBGMCU_LPDMA1_CH7_STOP    DBGMCU_AHB1FZR_DBG_LPDMA1_7_STOP  /*!< The counter clock of LPDMA1 channel 7 is stopped when the core is in debug mode */
#endif /* LPDMA1_CH7 */
#if defined(LPDMA2_CH0)
#define LL_DBGMCU_LPDMA2_CH0_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_0_STOP  /*!< The counter clock of LPDMA2 channel 0 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH0 */
#if defined(LPDMA2_CH1)
#define LL_DBGMCU_LPDMA2_CH1_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_1_STOP  /*!< The counter clock of LPDMA2 channel 1 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH1 */
#if defined(LPDMA2_CH2)
#define LL_DBGMCU_LPDMA2_CH2_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_2_STOP  /*!< The counter clock of LPDMA2 channel 2 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH2 */
#if defined(LPDMA2_CH3)
#define LL_DBGMCU_LPDMA2_CH3_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_3_STOP  /*!< The counter clock of LPDMA2 channel 3 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH3 */
#if defined(LPDMA2_CH4)
#define LL_DBGMCU_LPDMA2_CH4_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_4_STOP  /*!< The counter clock of LPDMA2 channel 4 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH4 */
#if defined(LPDMA2_CH5)
#define LL_DBGMCU_LPDMA2_CH5_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_5_STOP  /*!< The counter clock of LPDMA2 channel 5 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH5 */
#if defined(LPDMA2_CH6)
#define LL_DBGMCU_LPDMA2_CH6_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_6_STOP  /*!< The counter clock of LPDMA2 channel 6 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH6 */
#if defined(LPDMA2_CH7)
#define LL_DBGMCU_LPDMA2_CH7_STOP    DBGMCU_AHB1FZR_DBG_LPDMA2_7_STOP  /*!< The counter clock of LPDMA2 channel 7 is stopped when the core is in debug mode */
#endif /* LPDMA2_CH7 */
/**
  * @}
  */

/**
  * @}
  */

/* Exported macros ------------------------------------------------------------*/
/** @defgroup DBGMCU_LL_Exported_Macros LL DBGMCU Macros
  * @{
  */

/** @defgroup DBGMCU_LL_EM_WRITE_READ Common Write and read registers Macros
  * @{
  */

/**
  * @brief  Write a value to the DBGMCU register.
  * @param  reg Register to be written
  * @param  value Value to be written in the register
  */
#define LL_DBGMCU_WRITE_REG(reg, value) STM32_WRITE_REG((DBGMCU->reg), (value))

/**
  * @brief  Read a value from the DBGMCU register.
  * @param  reg Register to be read
  * @retval Register value
  */
#define LL_DBGMCU_READ_REG(reg) STM32_READ_REG(DBGMCU->reg)

/**
  * @}
  */

/**
  * @}
  */

/* Exported functions --------------------------------------------------------*/

/** @defgroup DBGMCU_LL_Exported_Functions LL DBGMCU Functions
  * @{
  */

/** @defgroup DBGMCU_LL_EF_ID DBGMCU Identifications
  * @{
  */

/**
  * @brief  Return the device identifier.
  * @rmtoll
  *  IDCODE    DEV_ID    LL_DBGMCU_GetDeviceID
  * @retval Returned value can be one of the following values:
  *         @arg @ref LL_DBGMCU_DEV_ID_C53X_C542 (*)
  *         @arg @ref LL_DBGMCU_DEV_ID_C55X_C562 (*)
  *         @arg @ref LL_DBGMCU_DEV_ID_C59X_C5A3 (*)
  *         @arg @ref LL_DBGMCU_DEV_ID_C5J1_C5K1 (*)
  *         @arg @ref LL_DBGMCU_DEV_ID_C5P1_C5Q1 (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE uint32_t LL_DBGMCU_GetDeviceID(void)
{
  return (uint32_t)(STM32_READ_BIT(DBGMCU->IDCODE, DBGMCU_IDCODE_DEV_ID));
}

/**
  * @brief  Return the device revision identifier.
  * @rmtoll
  *  IDCODE    REV_ID    LL_DBGMCU_GetRevisionID
  * @note This field indicates the revision of the device.
  * @retval Returned value can be one of the following values:
  *         @arg @ref LL_DBGMCU_REV_ID_A
  *         @arg @ref LL_DBGMCU_REV_ID_Z
  *         @arg @ref LL_DBGMCU_REV_ID_Y
  */
__STATIC_INLINE uint32_t LL_DBGMCU_GetRevisionID(void)
{
  return (uint32_t)(STM32_READ_BIT(DBGMCU->IDCODE, DBGMCU_IDCODE_REV_ID) >> DBGMCU_IDCODE_REV_ID_Pos);
}

/**
  * @}
  */

/** @defgroup DBGMCU_LL_EF_LOW_POWER_MODE DBGMCU Debug Low power mode
  * @{
  */

/**
  * @brief  Enable the debug module during low power mode.
  * @rmtoll
  *  CR    DBG_SLEEP       LL_DBGMCU_EnableDebugLowPowerMode \n
  *  CR    DBG_STOP        LL_DBGMCU_EnableDebugLowPowerMode \n
  *  CR    DBG_STANDBY     LL_DBGMCU_EnableDebugLowPowerMode
  * @param mode This parameter can be one or a combination of the following values:
  *        @arg @ref LL_DBGMCU_SLEEP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STOP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STANDBY_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_LP_MODE_DEBUG_ALL
  */
__STATIC_INLINE void LL_DBGMCU_EnableDebugLowPowerMode(uint32_t mode)
{
  STM32_SET_BIT(DBGMCU->CR, mode);
}

/**
  * @brief  Disable the debug module during low power mode.
  * @rmtoll
  *  CR    DBG_SLEEP       LL_DBGMCU_DisableDebugLowPowerMode \n
  *  CR    DBG_STOP        LL_DBGMCU_DisableDebugLowPowerMode \n
  *  CR    DBG_STANDBY     LL_DBGMCU_DisableDebugLowPowerMode
  * @param mode This parameter can be one or a combination of the following values:
  *        @arg @ref LL_DBGMCU_SLEEP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STOP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STANDBY_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_LP_MODE_DEBUG_ALL
  */
__STATIC_INLINE void LL_DBGMCU_DisableDebugLowPowerMode(uint32_t mode)
{
  STM32_CLEAR_BIT(DBGMCU->CR, mode);
}

/**
  * @brief  Check whether the debug module during low power mode is enabled.
  * @rmtoll
  *  CR    DBG_SLEEP       LL_DBGMCU_IsEnabledDebugLowPowerMode \n
  *  CR    DBG_STOP        LL_DBGMCU_IsEnabledDebugLowPowerMode \n
  *  CR    DBG_STANDBY     LL_DBGMCU_IsEnabledDebugLowPowerMode
  * @param mode This parameter can be one of the following values:
  *        @arg @ref LL_DBGMCU_SLEEP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STOP_MODE_DEBUG
  *        @arg @ref LL_DBGMCU_STANDBY_MODE_DEBUG
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledDebugLowPowerMode(uint32_t mode)
{
  return ((STM32_READ_BIT(DBGMCU->CR, mode) == (mode)) ? 1UL : 0UL);
}

/**
  * @brief  Enable the debug module during Sleep mode.
  * @rmtoll
  *  CR    DBG_SLEEP    LL_DBGMCU_EnableDBGSleepMode
  */
__STATIC_INLINE void LL_DBGMCU_EnableDBGSleepMode(void)
{
  STM32_SET_BIT(DBGMCU->CR, DBGMCU_CR_DBG_SLEEP);
}

/**
  * @brief  Disable the debug module during Sleep mode.
  * @rmtoll
  *  CR    DBG_SLEEP    LL_DBGMCU_DisableDBGSleepMode
  */
__STATIC_INLINE void LL_DBGMCU_DisableDBGSleepMode(void)
{
  STM32_CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_DBG_SLEEP);
}

/**
  * @brief  Check whether the debug module during Sleep mode is enabled.
  * @rmtoll
  *  CR    DBG_SLEEP    LL_DBGMCU_IsEnabledDBGSleepMode
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledDBGSleepMode(void)
{
  return ((STM32_READ_BIT(DBGMCU->CR, DBGMCU_CR_DBG_SLEEP) == (DBGMCU_CR_DBG_SLEEP)) ? 1UL : 0UL);
}

/**
  * @brief  Enable the debug module during Stop mode.
  * @rmtoll
  *  CR    DBG_STOP    LL_DBGMCU_EnableDBGStopMode
  */
__STATIC_INLINE void LL_DBGMCU_EnableDBGStopMode(void)
{
  STM32_SET_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STOP);
}

/**
  * @brief  Disable the debug module during Stop mode.
  * @rmtoll
  *  CR    DBG_STOP    LL_DBGMCU_DisableDBGStopMode
  */
__STATIC_INLINE void LL_DBGMCU_DisableDBGStopMode(void)
{
  STM32_CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STOP);
}

/**
  * @brief  Check whether the debug module during Stop mode is enabled.
  * @rmtoll
  *  CR    DBG_STOP    LL_DBGMCU_IsEnabledDBGStopMode
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledDBGStopMode(void)
{
  return ((STM32_READ_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STOP) == (DBGMCU_CR_DBG_STOP)) ? 1UL : 0UL);
}

/**
  * @brief  Enable the debug module during Standby mode.
  * @rmtoll
  *  CR    DBG_STANDBY    LL_DBGMCU_EnableDBGStandbyMode
  */
__STATIC_INLINE void LL_DBGMCU_EnableDBGStandbyMode(void)
{
  STM32_SET_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STANDBY);
}

/**
  * @brief  Disable the debug module during Standby mode.
  * @rmtoll
  *  CR    DBG_STANDBY    LL_DBGMCU_DisableDBGStandbyMode
  */
__STATIC_INLINE void LL_DBGMCU_DisableDBGStandbyMode(void)
{
  STM32_CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STANDBY);
}

/**
  * @brief  Check whether the debug module during Standby mode is enabled.
  * @rmtoll
  *  CR    DBG_STANDBY    LL_DBGMCU_IsEnabledDBGStandbyMode
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledDBGStandbyMode(void)
{
  return ((STM32_READ_BIT(DBGMCU->CR, DBGMCU_CR_DBG_STANDBY) == (DBGMCU_CR_DBG_STANDBY)) ? 1UL : 0UL);
}

/**
  * @}
  */

/** @defgroup DBGMCU_LL_EF_TRACE_MANAGEMENT  DBGMCU Trace management
  * @{
  */

/**
  * @brief  Enable the trace pin output if SWD mode is selected.
  * @rmtoll
  *  CR    TRACE_IOEN    LL_DBGMCU_EnableTracePin \n
  *  CR    TRACE_MODE    LL_DBGMCU_EnableTracePin
  * @note   The I/O must be configured for JTDO/TRACESWO, the SWJ-DP
  *         must be in SWD mode, and this bit set to 1.
  */
__STATIC_INLINE void LL_DBGMCU_EnableTracePin(uint32_t trace_mode)
{
  STM32_MODIFY_REG(DBGMCU->CR, (DBGMCU_CR_TRACE_IOEN | DBGMCU_CR_TRACE_MODE), (DBGMCU_CR_TRACE_IOEN | trace_mode));
}

/**
  * @brief  Disable the Trace pin output.
  * @rmtoll
  *  CR    TRACE_IOEN    LL_DBGMCU_DisableTracePin
  * @note   The I/O must be configured for JTDO/TRACESWO, the SWJ-DP
  *         must be in SWD mode, and this bit set to 1.
  */
__STATIC_INLINE void LL_DBGMCU_DisableTracePin(void)
{
  STM32_CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_IOEN);
}

/**
  * @brief  Check if Trace pin output is enabled or disabled.
  * @rmtoll
  *  CR    TRACE_IOEN    LL_DBGMCU_IsEnabledTracePin
  * @note   The I/O must be configured for JTDO/TRACESWO, the SWJ-DP
  *         must be in SWD mode, and this bit set to 1.
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledTracePin(void)
{
  return ((STM32_READ_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_IOEN) == (DBGMCU_CR_TRACE_IOEN)) ? 1UL : 0UL);
}

/**
  * @brief  Enable the Trace port and clock.
  * @rmtoll
  *  CR    TRACE_EN    LL_DBGMCU_EnableTrace
  */
__STATIC_INLINE void LL_DBGMCU_EnableTrace(void)
{
  STM32_SET_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_EN);
}

/**
  * @brief  Disable the Trace port and clock.
  * @rmtoll
  *  CR    TRACE_EN    LL_DBGMCU_DisableTrace
  */
__STATIC_INLINE void LL_DBGMCU_DisableTrace(void)
{
  STM32_CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_EN);
}

/**
  * @brief  Check if the Trace port and clock is enabled or disabled.
  * @rmtoll
  *  CR    TRACE_EN    LL_DBGMCU_IsEnabledTrace
  * @retval State of bit (1 or 0).
  */
__STATIC_INLINE uint32_t LL_DBGMCU_IsEnabledTrace(void)
{
  return ((STM32_READ_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_EN) == DBGMCU_CR_TRACE_EN) ? 1UL : 0UL);
}

/**
  * @brief  Get Trace pin mode control.
  * @rmtoll
  *  CR    TRACE_IOEN    LL_DBGMCU_GetTracePinMode\n
  *  CR    TRACE_MODE    LL_DBGMCU_GetTracePinMode
  * @retval Returned value can be one of the following values:
  *         @arg @ref LL_DBGMCU_TRACE_ASYNCH
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE1
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE2
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE4
  */
__STATIC_INLINE uint32_t LL_DBGMCU_GetTracePinMode(void)
{
  return (uint32_t)(STM32_READ_BIT(DBGMCU->CR,  DBGMCU_CR_TRACE_MODE));
}

/**
  * @brief  Configure the Trace.
  * @rmtoll
  *  CR    TRACE_IOEN    LL_DBGMCU_ConfigTrace \n
  *  CR    TRACE_MODE    LL_DBGMCU_ConfigTrace
  * @param  trace_en This parameter can be one of the following values:
  *         @arg @ref LL_DBGMCU_TRACE_DISABLE
  *         @arg @ref LL_DBGMCU_TRACE_ENABLE
  * @param  trace_pin_mode This parameter can be one of the following values:
  *         @arg @ref LL_DBGMCU_TRACE_PIN_DISABLE
  *         @arg @ref LL_DBGMCU_TRACE_PIN_ENABLE
  * @param  trace_mode This parameter can be one of the following values:
  *         @arg @ref LL_DBGMCU_TRACE_ASYNCH
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE1
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE2
  *         @arg @ref LL_DBGMCU_TRACE_SYNCH_SIZE4
  */
__STATIC_INLINE void LL_DBGMCU_ConfigTrace(uint32_t trace_en, uint32_t trace_pin_mode, uint32_t trace_mode)
{
  STM32_MODIFY_REG(DBGMCU->CR, (DBGMCU_CR_TRACE_IOEN | DBGMCU_CR_TRACE_EN | DBGMCU_CR_TRACE_MODE),
                   (trace_en | trace_pin_mode | trace_mode));
}

/**
  * @}
  */

/** @defgroup DBGMCU_LL_EF_FREEZE_UNFREEZE LL DBGMCU Freeze/Unfreeze
  * @{
  */

/**
  * @brief  Freeze APB1_GRP1 peripherals.
  * @rmtoll
  *  APB1LFZR    DBG_xxxx_STOP    LL_DBGMCU_APB1_GRP1_FreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_TIM2_STOP
  *         @arg @ref LL_DBGMCU_TIM3_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM4_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM5_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM6_STOP
  *         @arg @ref LL_DBGMCU_TIM7_STOP
  *         @arg @ref LL_DBGMCU_TIM12_STOP
  *         @arg @ref LL_DBGMCU_WWDG_STOP
  *         @arg @ref LL_DBGMCU_IWDG_STOP
  *         @arg @ref LL_DBGMCU_I2C1_STOP
  *         @arg @ref LL_DBGMCU_I2C2_STOP (*)
  *         @arg @ref LL_DBGMCU_I2C3_STOP (*)
  *         @arg @ref LL_DBGMCU_I3C1_STOP
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB1_GRP1_FreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_SET_BIT_32(DBGMCU->APB1LFZR, periphs);
}

/**
  * @brief  Unfreeze APB1_GRP1 peripherals.
  * @rmtoll
  *  APB1LFZR    DBG_xxxx_STOP    LL_DBGMCU_APB1_GRP1_UnFreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_TIM2_STOP
  *         @arg @ref LL_DBGMCU_TIM3_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM4_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM5_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM6_STOP
  *         @arg @ref LL_DBGMCU_TIM7_STOP
  *         @arg @ref LL_DBGMCU_TIM12_STOP
  *         @arg @ref LL_DBGMCU_WWDG_STOP
  *         @arg @ref LL_DBGMCU_IWDG_STOP
  *         @arg @ref LL_DBGMCU_I2C1_STOP
  *         @arg @ref LL_DBGMCU_I2C2_STOP (*)
  *         @arg @ref LL_DBGMCU_I2C3_STOP (*)
  *         @arg @ref LL_DBGMCU_I3C1_STOP
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB1_GRP1_UnFreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_CLEAR_BIT_32(DBGMCU->APB1LFZR, periphs);
}

/**
  * @brief  Freeze APB2_GRP1 peripherals.
  * @rmtoll
  *  APB2FZR    DBG_XXXX_STOP    LL_DBGMCU_APB2_GRP1_FreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_TIM1_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM8_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM15_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM16_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM17_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM20_STOP (*)
  *         @arg @ref LL_DBGMCU_GFXTIM_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB2_GRP1_FreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_SET_BIT_32(DBGMCU->APB2FZR, periphs);
}

/**
  * @brief  Unfreeze APB2_GRP1 peripherals.
  * @rmtoll
  *  APB2FZR    DBG_XXXX_STOP    LL_DBGMCU_APB2_GRP1_UnFreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_TIM1_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM8_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM15_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM16_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM17_STOP (*)
  *         @arg @ref LL_DBGMCU_TIM20_STOP (*)
  *         @arg @ref LL_DBGMCU_GFXTIM_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB2_GRP1_UnFreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_CLEAR_BIT_32(DBGMCU->APB2FZR, periphs);
}

/**
  * @brief  Freeze APB3_GRP1 peripherals.
  * @rmtoll
  *  APB3FZR    DBG_XXXX_STOP    LL_DBGMCU_APB3_GRP1_FreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_LPTIM1_STOP (*)
  *         @arg @ref LL_DBGMCU_RTC_STOP
  *         @arg @ref LL_DBGMCU_I2C3_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB3_GRP1_FreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_SET_BIT_32(DBGMCU->APB3FZR, periphs);
}

/**
  * @brief  Unfreeze APB3_GRP1 peripherals.
  * @rmtoll
  *  APB3FZR    DBG_XXXX_STOP    LL_DBGMCU_APB3_GRP1_UnFreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_LPTIM1_STOP (*)
  *         @arg @ref LL_DBGMCU_RTC_STOP
  *         @arg @ref LL_DBGMCU_I2C3_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_APB3_GRP1_UnFreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_CLEAR_BIT_32(DBGMCU->APB3FZR, periphs);
}

/**
  * @brief  Freeze AHB1_GRP1 peripherals.
  * @rmtoll
  *  AHB1FZR    DBG_XXXX_STOP    LL_DBGMCU_AHB1_GRP1_FreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_LPDMA1_CH0_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH1_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH2_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH3_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH4_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH5_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH6_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH7_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH0_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH1_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH2_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH3_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH4_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH5_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH6_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH7_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_AHB1_GRP1_FreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_SET_BIT_32(DBGMCU->AHB1FZR, periphs);
}

/**
  * @brief  Unfreeze  peripherals.
  * @rmtoll
  *  AHB1FZR    DBG_XXXX_STOP    LL_DBGMCU_AHB1_GRP1_UnFreezePeriph
  * @param  periphs This parameter can be a combination of the following values:
  *         @arg @ref LL_DBGMCU_LPDMA1_CH0_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH1_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH2_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH3_STOP
  *         @arg @ref LL_DBGMCU_LPDMA1_CH4_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH5_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH6_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA1_CH7_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH0_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH1_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH2_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH3_STOP
  *         @arg @ref LL_DBGMCU_LPDMA2_CH4_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH5_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH6_STOP (*)
  *         @arg @ref LL_DBGMCU_LPDMA2_CH7_STOP (*)
  *
  * @note   (*) value not defined in all devices.
  */
__STATIC_INLINE void LL_DBGMCU_AHB1_GRP1_UnFreezePeriph(uint32_t periphs)
{
  STM32_ATOMIC_CLEAR_BIT_32(DBGMCU->AHB1FZR, periphs);
}

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */
#endif /* DBGMCU */

/**
  * @}
  */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* STM32C5XX_LL_DBGMCU_H */
