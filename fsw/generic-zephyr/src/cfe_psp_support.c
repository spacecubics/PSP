/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/cache.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/reboot.h>

#include "common_types.h"
#include "osapi.h"

#include "cfe_psp.h"
#include "cfe_psp_memory.h"

#include "target_config.h"

#define CFE_PSP_CPU_ID        (GLOBAL_CONFIGDATA.Default_CpuId)
#define CFE_PSP_CPU_NAME      (GLOBAL_CONFIGDATA.Default_CpuName)
#define CFE_PSP_SPACECRAFT_ID (GLOBAL_CONFIGDATA.Default_SpacecraftId)

extern CFE_PSP_MemoryBlock_t CFE_PSP_ZephyrReservedMemBlock;

void CFE_PSP_Restart(uint32 resetType)
{
    /*
     * Record the reset type for the next boot. A power-on reset clears the
     * reserved memory even where it survives the reboot.
     */
    CFE_PSP_ReservedMemoryMap.BootPtr->NextResetType    = resetType;
    CFE_PSP_ReservedMemoryMap.BootPtr->NextResetSubtype = CFE_PSP_RST_SUBTYPE_RESET_COMMAND;
    CFE_PSP_ReservedMemoryMap.BootPtr->ValidityFlag     = CFE_PSP_BOOTRECORD_VALID;

    CFE_PSP_FlushCaches(1, CFE_PSP_ZephyrReservedMemBlock.BlockPtr, CFE_PSP_ZephyrReservedMemBlock.BlockSize);

    sys_reboot(resetType == CFE_PSP_RST_TYPE_PROCESSOR ? SYS_REBOOT_WARM : SYS_REBOOT_COLD);
}

void CFE_PSP_Panic(int32 ErrorCode)
{
    printk("%s called with error code = 0x%08X. Exiting.\n", __func__, (unsigned int)ErrorCode);
    OS_ApplicationExit(ErrorCode);
}

void CFE_PSP_FlushCaches(uint32 type, void *address, uint32 size)
{
    if (type == 1)
    {
        /* No-ops without CONFIG_CACHE_MANAGEMENT */
        sys_cache_data_flush_range(address, size);
        sys_cache_instr_invd_range(address, size);
    }
}

uint32 CFE_PSP_GetProcessorId(void)
{
    return CFE_PSP_CPU_ID;
}

uint32 CFE_PSP_GetSpacecraftId(void)
{
    return CFE_PSP_SPACECRAFT_ID;
}

const char *CFE_PSP_GetProcessorName(void)
{
    return CFE_PSP_CPU_NAME;
}
