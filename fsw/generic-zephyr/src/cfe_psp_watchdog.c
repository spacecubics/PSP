/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#include "common_types.h"
#include "osapi.h"

#include <stdio.h>
#include <stdlib.h>

#include "cfe_psp.h"
#include "cfe_psp_config.h"

/* Milliseconds */
uint32 CFE_PSP_WatchdogValue = 0;

void CFE_PSP_WatchdogInit(void)
{
    /* No Zephyr watchdog device is driven yet; only the value is kept. */
    CFE_PSP_WatchdogValue = CFE_PSP_WATCHDOG_MAX;
}

void CFE_PSP_WatchdogEnable(void)
{
}

void CFE_PSP_WatchdogDisable(void)
{
}

void CFE_PSP_WatchdogService(void)
{
}

uint32 CFE_PSP_WatchdogGet(void)
{
    return CFE_PSP_WatchdogValue;
}

void CFE_PSP_WatchdogSet(uint32 WatchdogValue)
{
    CFE_PSP_WatchdogValue = WatchdogValue;
}
