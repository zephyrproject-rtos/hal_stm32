/**
  ******************************************************************************
  * @file    ll_sys.h
  * @author  MCD Application Team
  * @brief   Header for Link Layer system interface module
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

#ifndef LL_SYS_H
#define LL_SYS_H

#include "ll_intf.h"
#include "hci.h"
#include "cmsis_compiler.h"
#include <stdint.h>

#ifndef __ZEPHYR__
#define LL_DP_SLP_NO_WAKEUP                 ((uint32_t) ~(0) )
#define LL_INTERNAL_TMR_US_TO_STEPS(US)     (((US)*4)/125)
#endif

/**
  * @brief  Link Layer Status structure definition
  */
typedef enum
{
  LL_SYS_OK       = 0x00,
  LL_SYS_ERROR    = 0x01,
  LL_SYS_BUSY     = 0x02,
} ll_sys_status_t;

/**
  * @brief  Link Layer radio bus clock clients definition
  */
typedef enum
{
  LL_SYS_RADIO_HCLK_RADIO_ISR,    /* Radio interrupt event */
  LL_SYS_RADIO_HCLK_LL_EVT,       /* Link Layer event depending on radio activity */
  LL_SYS_RADIO_HCLK_LL_BG,        /* Link Layer background task */
  LL_SYS_RADIO_HCLK_BLEHOST_BG,   /* BLE Host background task */
  LL_SYS_RADIO_HCLK_PREIDLE,      /* Link Layer PRE IDLE task */
} ll_sys_radio_hclk_client_t;

/**
  * @brief  Link Layer deep sleep state
  */
typedef enum
{
  LL_SYS_DP_SLP_DISABLED = 0x00,
  LL_SYS_DP_SLP_ENABLED,
} ll_sys_dp_slp_state_t;

/* Link Layer system interface general module functions  ************************************************/
void ll_sys_init(void);
void ll_sys_reset(void);
void ll_sys_assert(uint8_t condition);
void ll_sys_get_rng(uint8_t *ptr_rnd, uint32_t len);
void ll_sys_radio_ack_ctrl(uint8_t enable);
void ll_sys_radio_wait_for_busclkrdy(void);
void ll_sys_setup_radio_intr(void (*intr_cb)());
void ll_sys_setup_radio_sw_low_intr(void (*intr_cb)());
void ll_sys_radio_sw_low_intr_trigger(uint8_t priority);
void ll_sys_radio_evt_not(uint8_t start);
void ll_sys_rco_clbr_not(uint8_t start);
void ll_sys_request_temperature(void);
void ll_sys_schldr_timing_update_not(Evnt_timing_t * p_evnt_timing);

extern int ll_intf_is_ptr_in_ble_mem(void* inp_ptr);
void HostStack_Process(void);

/* Link Layer system interface synchronisation module functions  ************************************************/
void ll_sys_bg_process(void);
void ll_sys_bg_process_init(void);
void ll_sys_schedule_bg_process(void);
void ll_sys_schedule_bg_process_isr(void);
void ll_sys_config_params(void);

/* Link Layer system interface critical sections module functions  ************************************************/
void ll_sys_enable_irq(void);
void ll_sys_disable_irq(void);
void ll_sys_enable_specific_irq(uint8_t isr_type);
void ll_sys_disable_specific_irq(uint8_t isr_type);
void ll_sys_phy_start_clbr(void);
void ll_sys_phy_stop_clbr(void);

/* Link Layer system interface deep sleep module functions  ************************************************/
#ifndef __ZEPHYR__
ll_sys_status_t ll_sys_dp_slp_init(void);
ll_sys_status_t ll_sys_dp_slp_enter(uint32_t dp_slp_duration);
#else
ll_sys_status_t ll_sys_dp_slp_enter(void);
#endif
ll_sys_status_t ll_sys_dp_slp_exit(void);
ll_sys_dp_slp_state_t ll_sys_dp_slp_get_state(void);
#ifndef __ZEPHYR__
void ll_sys_dp_slp_wakeup_evt_clbk(void const *ptr_arg);
#endif

#ifdef __ZEPHYR__
/* Link Layer system interface temperature calibration functions  ************************************************/
#if (USE_TEMPERATURE_BASED_RADIO_CALIBRATION == 1)
void ll_sys_bg_temperature_measurement_init(void);
void ll_sys_bg_temperature_measurement(void);
#endif /* USE_TEMPERATURE_BASED_RADIO_CALIBRATION */
#endif /* __ZEPHYR__ */

#ifndef __ZEPHYR__
#if (SUPPORT_PROFILE != PROFILE_DISABLED)
ble_stat_t ll_sys_advanced_profile_init(uint32_t* drift_values, uint32_t* exec_values,
			      const uint8_t drift_size, const uint8_t exec_size,
			      profiming_timing_clbk max_profiling_time_detected_cbk);

void ll_sys_get_timing_stats( uint32_t* exec_time, uint32_t* drift_time, uint32_t* average_drift_time,
			      uint8_t reset_timing );

ble_stat_t ll_sys_get_advanced_timing_stats( uint32_t* exec_time, uint32_t* drift_time,
				    uint8_t reset_timing );
#endif
#endif /* __ZEPHYR__ */

#if (SUPPORT_BLE == 1)
/**
  * @brief  Updating Link Layer BLE timings
  * @param  drift_time[in]: number of Link Layer sleep timer cycles (1 cycle = 31us) for the DRIFT TIME timing.
  * @param  exec_time[in]: number of Link Layer sleep timer cycles (1 cycle = 31us)  for the EXEC TIME timing.
  * @note   This interface needs to be called after system initialization
  *         and before starting any radio activity.
  * @retval uint32_t : Effective EXEC_Time value computed from the exec_time value profiled and given in parameter.
  */
uint32_t ll_sys_config_BLE_schldr_timings(uint8_t drift_time, uint8_t exec_time);
#endif /* SUPPORT_BLE */

#endif /* LL_SYS_H */