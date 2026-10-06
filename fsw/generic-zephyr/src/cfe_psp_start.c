/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/sys/printk.h>

#include "common_types.h"
#include "osapi.h"

#include "cfe_psp.h"
#include "cfe_psp_memory.h"
#include "cfe_psp_module.h"
#include "pspconfig.h"

#include "target_config.h"

#define CFE_PSP_MAIN_FUNCTION       (*GLOBAL_CONFIGDATA.CfeConfig->SystemMain)
#define CFE_PSP_NONVOL_STARTUP_FILE (GLOBAL_CONFIGDATA.CfeConfig->NonvolStartupFile)

/* Called by the OSAL BSP's main(). */
void OS_Application_Startup(void)
{
    CFE_PSP_Main();
}

void CFE_PSP_Main(void)
{
    CFE_PSP_ReservedMemoryBootRecord_t *BootPtr;
    uint32                              reset_type;
    uint32                              reset_subtype;
    osal_id_t                           fs_id;
    int32                               Status;

    Status = OS_API_Init();
    if (Status != OS_SUCCESS)
    {
        /* OS_printf may not work if OS_API_Init() failed */
        printk("CFE_PSP: OS_API_Init() failure\n");
        CFE_PSP_Panic(Status);
    }

    CFE_PSP_SetupReservedMemoryMap();

    /* A relative path resolves against CONFIG_CFS_OSAL_FILESYS_ROOT. */
    Status = OS_FileSysAddFixedMap(&fs_id, CFE_PSP_CF_VIRTUAL_MAPPING, "/cf");
    if (Status != OS_SUCCESS)
    {
        /* Informational only; cFE reports the missing startup script. */
        OS_printf("CFE_PSP: OS_FileSysAddFixedMap() failure: %d\n", (int)Status);
    }

    CFE_PSP_ModuleInit();

    /*
     * The reserved memory is not cleared at boot, so a valid boot record
     * means the memory survived the reset.
     */
    BootPtr = CFE_PSP_ReservedMemoryMap.BootPtr;
    if (BootPtr->ValidityFlag == CFE_PSP_BOOTRECORD_VALID && BootPtr->NextResetType == CFE_PSP_RST_TYPE_PROCESSOR)
    {
        reset_type    = CFE_PSP_RST_TYPE_PROCESSOR;
        reset_subtype = BootPtr->NextResetSubtype;
    }
    else
    {
        reset_type    = CFE_PSP_RST_TYPE_POWERON;
        reset_subtype = CFE_PSP_RST_SUBTYPE_POWER_CYCLE;
    }

    CFE_PSP_InitProcessorReservedMemory(reset_type);

    CFE_PSP_MAIN_FUNCTION(reset_type, reset_subtype, 1, CFE_PSP_NONVOL_STARTUP_FILE);
}
