/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef CFE_PSP_CONFIG_H
#define CFE_PSP_CONFIG_H

#include "common_types.h"

#include <zephyr/kernel.h>

/* Maximum number of entries in the memory range table */
#define CFE_PSP_MEM_TABLE_SIZE 10

/* Number of exception log entries kept in reserved memory */
#define CFE_PSP_MAX_EXCEPTION_ENTRIES 1

/* Period of the soft timebase in microseconds */
#define CFE_PSP_SOFT_TIMEBASE_PERIOD 10000

/*
 * Marks a boot record written by this PSP, as opposed to memory
 * contents left over from a power cycle.
 */
#define CFE_PSP_BOOTRECORD_VALID   ((uint32)0x2aebe984)
#define CFE_PSP_BOOTRECORD_INVALID (~CFE_PSP_BOOTRECORD_VALID)

/*
 * Kept at the start of the reserved memory, which is not cleared at boot.
 * The next boot reports NextResetType and NextResetSubtype; CFE_PSP_Restart
 * sets them, otherwise a reset that keeps the memory is a processor reset
 * of undefined cause.
 */
typedef struct
{
    uint32 ValidityFlag;
    uint32 NextResetType;
    uint32 NextResetSubtype;
} CFE_PSP_ReservedMemoryBootRecord_t;

/* Identifies the faulting thread in an exception log entry */
typedef k_tid_t CFE_PSP_Exception_SysTaskId_t;

/* Platform context saved with an exception log entry */
typedef struct
{
    uint32 reserved; /* Prevents an empty structure */
} CFE_PSP_Exception_ContextDataEntry_t;

/* Watchdog timeout limits in milliseconds */
#define CFE_PSP_WATCHDOG_MIN (0)
#define CFE_PSP_WATCHDOG_MAX (0xFFFFFFFF)

/* Number of EEPROM banks */
#define CFE_PSP_NUM_EEPROM_BANKS 1

/* Alignment of each block within the reserved memory */
#define CFE_PSP_MEMALIGN_MASK ((cpuaddr)0x7F)

#endif
