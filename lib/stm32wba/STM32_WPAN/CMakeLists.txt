# Copyright (c) 2025 STMicroelectronics
#
# SPDX-License-Identifier: Apache-2.0
if(CONFIG_BT_STM32WBA)
  zephyr_compile_definitions(BLE_LL)
endif()
if(CONFIG_IEEE802154_STM32WBA)
  zephyr_compile_definitions(MAC)
  zephyr_compile_definitions(MAC_LAYER)
endif()

if(CONFIG_BT_STM32WBA)
  zephyr_include_directories(ble/stack/include)
  zephyr_include_directories(ble/stack/include/auto)
endif()
if(CONFIG_IEEE802154_STM32WBA)
  zephyr_include_directories(link_layer/ll_cmd_lib/inc/ot_inc)
endif()
zephyr_include_directories(inc)
zephyr_include_directories(link_layer/ll_cmd_lib/inc)
zephyr_include_directories(link_layer/ll_cmd_lib/inc/_40nm_reg_files)
zephyr_include_directories(link_layer/ll_sys/inc)

zephyr_sources(link_layer/ll_sys/src/ll_sys_cs.c)
zephyr_sources(link_layer/ll_sys/src/ll_sys_dp_slp.c)
zephyr_sources(link_layer/ll_sys/src/ll_sys_intf.c)
zephyr_sources(link_layer/ll_sys/src/ll_sys_startup.c)
