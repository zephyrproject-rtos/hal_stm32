/*
 * Placeholder STM32 assert header
 *
 * The following directive in LL drivers (*_ll.c) includes this header:
 *	#include "stm32_assert.h"
 *
 * LL drivers expect this header to define the assert_param(expr) macro,
 * but the <stm32SSxx_hal_conf.h> header (which every LL driver includes
 * indirectly) already defines assert_param() appropriately.
 *
 * Provide this empty file to satisfy the include directive, and leave
 * the task of defining assert_param() to the HAL header.
 */
