/**
  **********************************************************************************************************************
  * @file    stm32c5xx_hal_dbgmcu.c
  * @brief   DBGMCU HAL module driver.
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

/* Includes ----------------------------------------------------------------------------------------------------------*/
#include "stm32_hal.h"

/** @addtogroup STM32C5xx_HAL_Driver
  * @{
  */

#if defined (DBGMCU)
#if defined(USE_HAL_DBGMCU_MODULE) && (USE_HAL_DBGMCU_MODULE == 1U)
/** @addtogroup DBGMCU
  * @{
  */

/** @defgroup DBGMCU_Introduction DBGMCU Introduction
  * @{

   The DBGMCU hardware abstraction layer provides a set of APIs to configure and control the DBGMCU (Debug MCU)
   peripheral on STM32 microcontrollers.

   This driver facilitates access to debugging features by enabling easy management of peripheral and clock behavior
   during debug sessions.

  The DBGMCU includes the following features:

    - Retrieve the revision identification and the device identification.

     - Maintain the clock and power for the system debug component during low power modes
       (such as Sleep, Stop and Standby modes).

    - Freeze and unfreeze the clock for specific peripherals when the CPU is halted in debug mode.

  */
/**
  * @}
  */

/** @defgroup DBGMCU_How_To_Use DBGMCU How To Use
  * @{

# How to use the DBGMCU HAL module driver

## The DBGMCU HAL driver can be used as follows:

Use these three API sets to:

1. Identify the device:
  Use this feature to get information about the device.
   - Get the device revision:
    - Get the device revision with HAL_DBGMCU_GetRevisionID().
   - Get the device identifier:
    - Get the device identifier with HAL_DBGMCU_GetDeviceID().

2. Debug during low power mode:
   Use the following APIs to debug peripherals during low power modes.
   - Enable or disable the debug module during Sleep, Stop and Standby modes:
     - Use HAL_DBGMCU_EnableDebugLowPowerMode() to enable the debug module and
       HAL_DBGMCU_DisableDebugLowPowerMode() to disable the debug module.
   - Check whether the debug module is enabled during Sleep, Stop and Standby modes:
     - Use HAL_DBGMCU_IsEnabledDebugLowPowerMode() to check the debug module status.

3. Manage trace functionality:
  Use this feature to activate and check the trace pin.
   - Set the trace pin mode or disable the trace pin:
     - Use HAL_DBGMCU_EnableTracePin() to enable the trace pin mode and HAL_DBGMCU_DisableTracePin()
       to disable it.
   - Check whether the trace pin is enabled:
     - Use HAL_DBGMCU_IsEnabledTracePin() to check the trace pin status.
   Use this feature to manage the trace functionality.
   - Enable or disable the trace port and clock:
     - Use HAL_DBGMCU_EnableTrace() to enable the trace port and clock, and HAL_DBGMCU_DisableTrace() to disable it.
   - Check whether the trace port and clock is enabled:
     - Use HAL_DBGMCU_IsEnabledTrace() to check the trace status.
   - Configure the trace pin mode:
     - Use HAL_DBGMCU_SetConfigTrace() to configure all trace feature parameters.
   - Check the current trace pin mode:
     - Use HAL_DBGMCU_GetTracePinMode() to get the current trace pin mode.

4. Freeze and unfreeze clock peripherals:
   The DBGMCU peripheral allows certain peripherals to be suspended in debug mode when the CPU is halted.
   - Freeze and unfreeze PPPi peripherals:
     - Use HAL_DBGMCU_PPPi_Freeze() to freeze PPPi peripherals and HAL_DBGMCU_PPPi_UnFreeze() to unfreeze them.
  */
/**
  * @}
  */

/** @defgroup DBGMCU_Configuration_Table DBGMCU Configuration Table
  * @{
# Configuration inside the DBGMCU driver

Config defines        | Description        | Default value | Note
----------------------| ---------------    | ------------- | -----------------------------------------------------------
USE_HAL_DBGMCU_MODULE | from hal_conf.h    | 1U            | When set, HAL DBGMCU module is enabled.
USE_ASSERT_DBG_PARAM  | from IDE           | None          | When defined, enable the params assert.

  */
/**
  * @}
  */

/* Private typedef ---------------------------------------------------------------------------------------------------*/
/* Private define ----------------------------------------------------------------------------------------------------*/
/* Private macros ----------------------------------------------------------------------------------------------------*/
/** @defgroup DBGMCU_Private_Macros DBGMCU Private Macros
  * @{
  */

/*! Set Low power mode (Sleep, Stop and Standby modes) check macro */
#define IS_DBGMCU_DEBUG_LP_MODE(mode)                    \
  ((((mode) & HAL_DBGMCU_LP_MODE_DEBUG_ALL)  != 0U)      \
   && (((mode) & (~HAL_DBGMCU_LP_MODE_DEBUG_ALL)) == 0U))

/*! Get low power mode (Sleep, Stop and Standby modes) check macro */
#define IS_DBGMCU_GET_DEBUG_LP_MODE(mode)        \
  (((mode) == HAL_DBGMCU_STOP_MODE_DEBUG)        \
   || ((mode) == HAL_DBGMCU_STANDBY_MODE_DEBUG)  \
   || ((mode) == HAL_DBGMCU_SLEEP_MODE_DEBUG))

/*! Enable the trace check macro */
#define IS_DBGMCU_TRACE_STATE(mode)       \
  (((mode) == HAL_DBGMCU_TRACE_DISABLE)   \
   || ((mode) == HAL_DBGMCU_TRACE_ENABLE))

/*! Enable the trace pin check macro */
#define IS_DBGMCU_TRACE_PIN_STATE(mode)       \
  (((mode) == HAL_DBGMCU_TRACE_PIN_DISABLE)   \
   || ((mode) == HAL_DBGMCU_TRACE_PIN_ENABLE))

/*! Set the trace pin assignment mode check macro */
#define IS_DBGMCU_TRACE_PIN_MODE(mode)  \
  (((mode) == HAL_DBGMCU_TRACE_ASYNCH)         \
   || ((mode) == HAL_DBGMCU_TRACE_SYNCH_SIZE1) \
   || ((mode) == HAL_DBGMCU_TRACE_SYNCH_SIZE2) \
   || ((mode) == HAL_DBGMCU_TRACE_SYNCH_SIZE4))
/**
  * @}
  */

/* Private variables -------------------------------------------------------------------------------------------------*/
/* Exported variables ------------------------------------------------------------------------------------------------*/
/* Private function prototypes ---------------------------------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------------------------------------------------*/

/** @addtogroup DBGMCU_Exported_Functions
  * @{
  */

/** @addtogroup DBGMCU_Exported_Functions_Group1
  * @{
  This section provides functions to get the device identity:
  - Call HAL_DBGMCU_GetRevisionID() function to get the device revision identifier.
  - Call HAL_DBGMCU_GetDeviceID() function to get the device identifier.
  */

/**
  * @brief  Returns the device revision identifier.
  * @note   This field indicates the revision ID of the device.
  *         - For STM32C53x/54x:
  *             - 0x1000: revision A
  *             - 0x1001: revision Z
  *         - For STM32C55x/56x:
  *             - 0x1001: revision Z
  *             - 0x1003: revision Y
  *         - For STM32C59x/5Ax:
  *             - 0x1000: revision A
  *             - 0x1001: revision Z
  *         - For STM32C5J1/5K1:
  *             - 0x1000: revision A
  *             - 0x1001: revision Z
  *         - For STM32C5P1/5Q1:
  *             - 0x1000: revision A
  *             - 0x1001: revision Z
  * @retval uint32_t Value of device revision ID.
  */
uint32_t HAL_DBGMCU_GetRevisionID(void)
{
  return LL_DBGMCU_GetRevisionID();
}

/**
  * @brief  Returns the device identifier.
  * @retval HAL_DBGMCU_DEV_ID_C53X_C542 device ID for STM32C53x/542.
  * @retval HAL_DBGMCU_DEV_ID_C55X_C562 device ID for STM32C55x/562.
  * @retval HAL_DBGMCU_DEV_ID_C59X_C5A3 device ID for STM32C59x/5A3.
  * @retval HAL_DBGMCU_DEV_ID_C5J1_C5K1 device ID for STM32C5J1/5K1.
  * @retval HAL_DBGMCU_DEV_ID_C5P1_C5Q1 device ID for STM32C5P1/5Q1.
  */
hal_dbgmcu_device_id_t HAL_DBGMCU_GetDeviceID(void)
{
  return (hal_dbgmcu_device_id_t)LL_DBGMCU_GetDeviceID();
}
/**
  * @}
  */

/** @addtogroup DBGMCU_Exported_Functions_Group2
  * @{
  This section provides functions allowing to debug peripherals during low power mode
  (Sleep, Stop and Standby modes):
  - Call HAL_DBGMCU_EnableDebugLowPowerMode() function to enable the debug module during
    Sleep, Stop and Standby modes.
  - Call HAL_DBGMCU_DisableDebugLowPowerMode() function to disable the debug module during
    Sleep, Stop and Standby modes.
  - Call HAL_DBGMCU_IsEnabledDebugLowPowerMode() function to check the debug module during
    Sleep, Stop and Standby modes activation.
  */

/**
  * @brief Enable the Debug Module during low power mode (Sleep, Stop and Standby modes).
  * @param mode This parameter can be one or a combination of the following values:
  *             @arg HAL_DBGMCU_SLEEP_MODE_DEBUG   : Debug during Sleep mode.
  *             @arg HAL_DBGMCU_STOP_MODE_DEBUG    : Debug during Stop modes.
  *             @arg HAL_DBGMCU_STANDBY_MODE_DEBUG : Debug during Standby mode.
  *             @arg HAL_DBGMCU_LP_MODE_DEBUG_ALL  : Debug during all Low power modes.
  */
void HAL_DBGMCU_EnableDebugLowPowerMode(uint32_t mode)
{
  ASSERT_DBG_PARAM(IS_DBGMCU_DEBUG_LP_MODE(mode));

  LL_DBGMCU_EnableDebugLowPowerMode(mode);
}

/**
  * @brief Disable the Debug Module during low power mode (Sleep, Stop and Standby modes).
  * @param mode This parameter can be one or a combination of the following values:
  *             @arg HAL_DBGMCU_SLEEP_MODE_DEBUG   : Debug during Sleep mode.
  *             @arg HAL_DBGMCU_STOP_MODE_DEBUG    : Debug during Stop modes.
  *             @arg HAL_DBGMCU_STANDBY_MODE_DEBUG : Debug during Standby mode.
  *             @arg HAL_DBGMCU_LP_MODE_DEBUG_ALL  : Debug during all Low power modes.
  */
void HAL_DBGMCU_DisableDebugLowPowerMode(uint32_t mode)
{
  ASSERT_DBG_PARAM(IS_DBGMCU_DEBUG_LP_MODE(mode));

  LL_DBGMCU_DisableDebugLowPowerMode(mode);
}

/**
  * @brief  Check that the Debug Module during low power mode (Sleep, Stop and Standby modes)
  * is enabled.
  * @param  mode This parameter can be one of the following values:
  *             @arg HAL_DBGMCU_SLEEP_MODE_DEBUG   : Debug during Sleep mode.
  *             @arg HAL_DBGMCU_STOP_MODE_DEBUG    : Debug during Stop modes.
  *             @arg HAL_DBGMCU_STANDBY_MODE_DEBUG : Debug during Standby mode.
  * @retval hal_dbgmcu_dbg_low_power_mode_status_t Debug in low power mode activation.
  */
hal_dbgmcu_dbg_low_power_mode_status_t HAL_DBGMCU_IsEnabledDebugLowPowerMode(uint32_t mode)
{
  ASSERT_DBG_PARAM(IS_DBGMCU_GET_DEBUG_LP_MODE(mode));

  return ((hal_dbgmcu_dbg_low_power_mode_status_t)LL_DBGMCU_IsEnabledDebugLowPowerMode(mode));
}

/**
  * @}
  */

/** @addtogroup DBGMCU_Exported_Functions_Group3
  * @{
  This section provides functions allowing to activate and check the trace pin.
  - Call HAL_DBGMCU_EnableTracePin() function to set the trace pin and mode.
  - Call HAL_DBGMCU_DisableTracePin() function to disable the trace pin.
  - Call HAL_DBGMCU_IsEnabledTracePin() function to check the trace pin status.
  This section provides functions allowing to manage the trace functionality of the DBGMCU Module.
   - Call HAL_DBGMCU_EnableTrace() function to enable the trace port and clock.
   - Call HAL_DBGMCU_DisableTrace() function to disable the trace port and clock.
   - Call HAL_DBGMCU_IsEnabledTrace() function to check the trace port and clock status.
   - Call HAL_DBGMCU_SetConfigTrace() function to configure all trace feature parameters.
   - Call HAL_DBGMCU_GetTraceMode() function to get the trace pin mode.
  */

/**
  * @brief Enable trace pin.
  * @param mode Trace pin mode.
  */
void HAL_DBGMCU_EnableTracePin(hal_dbgmcu_trace_pin_mode_t mode)
{
  ASSERT_DBG_PARAM(IS_DBGMCU_TRACE_PIN_MODE(mode));

  LL_DBGMCU_EnableTracePin((uint32_t) mode);
}

/**
  * @brief Disable the trace pin.
  */
void HAL_DBGMCU_DisableTracePin(void)
{
  LL_DBGMCU_DisableTracePin();
}

/**
  * @brief Check if the trace pin is enabled.
  * @retval hal_dbgmcu_trace_pin_status_t Trace pin status.
  */
hal_dbgmcu_trace_pin_status_t HAL_DBGMCU_IsEnabledTracePin(void)
{
  return ((hal_dbgmcu_trace_pin_status_t)LL_DBGMCU_IsEnabledTracePin());
}

/**
  * @brief Enable the trace port and clock.
  */
void HAL_DBGMCU_EnableTrace(void)
{
  LL_DBGMCU_EnableTrace();
}

/**
  * @brief Disable the trace port and clock.
  */
void HAL_DBGMCU_DisableTrace(void)
{
  LL_DBGMCU_DisableTrace();
}

/**
  * @brief Check if the trace port and clock are enabled.
  * @retval hal_dbgmcu_trace_status_t Trace clock status.
  */
hal_dbgmcu_trace_status_t HAL_DBGMCU_IsEnabledTrace(void)
{
  return ((hal_dbgmcu_trace_status_t)LL_DBGMCU_IsEnabledTrace());
}

/**
  * @brief Configure the trace feature.
  * @param trace_en     This parameter is an element of @ref hal_dbgmcu_trace_state_t enumeration.
  * @param trace_pin_en This parameter is an element of @ref hal_dbgmcu_trace_pin_state_t enumeration.
  * @param mode         This parameter is an element of @ref hal_dbgmcu_trace_pin_mode_t enumeration.
  */
void HAL_DBGMCU_SetConfigTrace(hal_dbgmcu_trace_state_t trace_en, hal_dbgmcu_trace_pin_state_t trace_pin_en,
                               hal_dbgmcu_trace_pin_mode_t trace_mode)
{

  ASSERT_DBG_PARAM(IS_DBGMCU_TRACE_STATE(trace_en));
  ASSERT_DBG_PARAM(IS_DBGMCU_TRACE_PIN_STATE(trace_pin_en));
  ASSERT_DBG_PARAM(IS_DBGMCU_TRACE_PIN_MODE(trace_mode));

  LL_DBGMCU_ConfigTrace((uint32_t)trace_en, (uint32_t)trace_pin_en, (uint32_t)trace_mode);
}

/**
  * @brief Get trace pin mode.
  * @retval hal_dbgmcu_trace_pin_mode_t Trace pin mode.
  */
hal_dbgmcu_trace_pin_mode_t HAL_DBGMCU_GetTracePinMode(void)
{
  return ((hal_dbgmcu_trace_pin_mode_t)LL_DBGMCU_GetTracePinMode());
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
#endif /* USE_HAL_DBGMCU_MODULE */
#endif /* DBGMCU */

/**
  * @}
  */
