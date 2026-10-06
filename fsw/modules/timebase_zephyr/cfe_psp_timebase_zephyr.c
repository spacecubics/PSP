/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * CFE timebase from the Zephyr system clock: the 64-bit hardware cycle
 * counter where the timer driver provides one, otherwise the 64-bit
 * kernel tick count.
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "cfe_psp.h"
#include "cfe_psp_module.h"

CFE_PSP_MODULE_DECLARE_SIMPLE(timebase_zephyr);

void timebase_zephyr_Init(uint32 PspModuleId)
{
    printk("CFE_PSP: Using the Zephyr system clock as CFE timebase\n");
}

static uint64 CFE_PSP_TimebaseCount(void)
{
#ifdef CONFIG_TIMER_HAS_64BIT_CYCLE_COUNTER
    return k_cycle_get_64();
#else
    return (uint64)k_uptime_ticks();
#endif
}

static uint32 CFE_PSP_TimebaseFrequency(void)
{
#ifdef CONFIG_TIMER_HAS_64BIT_CYCLE_COUNTER
    return (uint32)sys_clock_hw_cycles_per_sec();
#else
    return CONFIG_SYS_CLOCK_TICKS_PER_SEC;
#endif
}

void CFE_PSP_Get_Timebase(uint32 *Tbu, uint32 *Tbl)
{
    uint64 Count = CFE_PSP_TimebaseCount();

    *Tbu = (uint32)(Count >> 32);
    *Tbl = (uint32)Count;
}

void CFE_PSP_GetTime(OS_time_t *LocalTime)
{
    uint64 Count = CFE_PSP_TimebaseCount();
    uint64 Freq  = CFE_PSP_TimebaseFrequency();

    /* The remainder is below Freq (a uint32), so the product fits in 64 bits. */
    *LocalTime = OS_TimeAssembleFromNanoseconds((int64)(Count / Freq), (uint32)(((Count % Freq) * 1000000000U) / Freq));
}

uint32 CFE_PSP_GetTimerTicksPerSecond(void)
{
    return CFE_PSP_TimebaseFrequency();
}

uint32 CFE_PSP_GetTimerLow32Rollover(void)
{
    /* The low word of CFE_PSP_Get_Timebase rolls over at 2^32. */
    return 0;
}
