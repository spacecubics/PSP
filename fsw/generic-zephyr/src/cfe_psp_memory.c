/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string.h>

#include <zephyr/devicetree.h>
#include <zephyr/linker/devicetree_regions.h>
#include <zephyr/linker/linker-defs.h>
#include <zephyr/linker/section_tags.h>
#include <zephyr/sys/device_mmio.h>

#include "common_types.h"
#include "osapi.h"

#include "cfe_psp.h"
#include "cfe_psp_config.h"
#include "cfe_psp_memory.h"

#include "target_config.h"

#define CFE_PSP_CDS_SIZE             (GLOBAL_CONFIGDATA.CfeConfig->CdsSize)
#define CFE_PSP_RESET_AREA_SIZE      (GLOBAL_CONFIGDATA.CfeConfig->ResetAreaSize)
#define CFE_PSP_USER_RESERVED_SIZE   (GLOBAL_CONFIGDATA.CfeConfig->UserReservedSize)
#define CFE_PSP_RAM_DISK_SECTOR_SIZE (GLOBAL_CONFIGDATA.CfeConfig->RamDiskSectorSize)
#define CFE_PSP_RAM_DISK_NUM_SECTORS (GLOBAL_CONFIGDATA.CfeConfig->RamDiskTotalSectors)

typedef struct
{
    CFE_PSP_ReservedMemoryBootRecord_t BootRecord;
    CFE_PSP_ExceptionStorage_t         ExceptionStorage;
} CFE_PSP_ZephyrReservedAreaFixedLayout_t;

#define CFE_PSP_RESERVED_MEM_NODE DT_CHOSEN(cfs_psp_reserved_memory)

#if !DT_HAS_CHOSEN(cfs_psp_reserved_memory)
#error "The devicetree needs a cfs,psp-reserved-memory chosen node"
#elif !DT_NODE_HAS_COMPAT_STATUS(CFE_PSP_RESERVED_MEM_NODE, zephyr_memory_region, okay)
#error "The cfs,psp-reserved-memory chosen node must be an enabled zephyr,memory-region"
#endif

/*
 * Fills the NOLOAD linker section of the devicetree memory region, which is
 * not zero-initialized at boot, so the contents survive a warm reboot on
 * targets whose RAM keeps its contents across one.
 */
static uint8 CFE_PSP_ZephyrReservedMem[DT_REG_SIZE(CFE_PSP_RESERVED_MEM_NODE)] __aligned(CFE_PSP_MEMALIGN_MASK + 1)
    __attribute__((__section__(LINKER_DT_NODE_REGION_NAME(CFE_PSP_RESERVED_MEM_NODE))));

CFE_PSP_ReservedMemoryMap_t CFE_PSP_ReservedMemoryMap = {0};

CFE_PSP_MemoryBlock_t CFE_PSP_ZephyrReservedMemBlock;

int32 CFE_PSP_GetCDSSize(uint32 *SizeOfCDS)
{
    if (SizeOfCDS == NULL)
    {
        return CFE_PSP_ERROR;
    }

    *SizeOfCDS = CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize;
    return CFE_PSP_SUCCESS;
}

int32 CFE_PSP_WriteToCDS(const void *PtrToDataToWrite, uint32 CDSOffset, uint32 NumBytes)
{
    uint8 *CopyPtr;

    if (PtrToDataToWrite == NULL || CDSOffset >= CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize
        || NumBytes > CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize - CDSOffset)
    {
        return CFE_PSP_ERROR;
    }

    CopyPtr = CFE_PSP_ReservedMemoryMap.CDSMemory.BlockPtr;
    memcpy(CopyPtr + CDSOffset, PtrToDataToWrite, NumBytes);
    return CFE_PSP_SUCCESS;
}

int32 CFE_PSP_ReadFromCDS(void *PtrToDataToRead, uint32 CDSOffset, uint32 NumBytes)
{
    const uint8 *CopyPtr;

    if (PtrToDataToRead == NULL || CDSOffset >= CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize
        || NumBytes > CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize - CDSOffset)
    {
        return CFE_PSP_ERROR;
    }

    CopyPtr = CFE_PSP_ReservedMemoryMap.CDSMemory.BlockPtr;
    memcpy(PtrToDataToRead, CopyPtr + CDSOffset, NumBytes);
    return CFE_PSP_SUCCESS;
}

int32 CFE_PSP_GetResetArea(cpuaddr *PtrToResetArea, uint32 *SizeOfResetArea)
{
    if (SizeOfResetArea == NULL || PtrToResetArea == NULL)
    {
        return CFE_PSP_ERROR;
    }

    *PtrToResetArea  = (cpuaddr)CFE_PSP_ReservedMemoryMap.ResetMemory.BlockPtr;
    *SizeOfResetArea = CFE_PSP_ReservedMemoryMap.ResetMemory.BlockSize;
    return CFE_PSP_SUCCESS;
}

int32 CFE_PSP_GetUserReservedArea(cpuaddr *PtrToUserArea, uint32 *SizeOfUserArea)
{
    if (SizeOfUserArea == NULL || PtrToUserArea == NULL)
    {
        return CFE_PSP_ERROR;
    }

    *PtrToUserArea  = (cpuaddr)CFE_PSP_ReservedMemoryMap.UserReservedMemory.BlockPtr;
    *SizeOfUserArea = CFE_PSP_ReservedMemoryMap.UserReservedMemory.BlockSize;
    return CFE_PSP_SUCCESS;
}

int32 CFE_PSP_GetVolatileDiskMem(cpuaddr *PtrToVolDisk, uint32 *SizeOfVolDisk)
{
    if (SizeOfVolDisk == NULL || PtrToVolDisk == NULL)
    {
        return CFE_PSP_ERROR;
    }

    *PtrToVolDisk  = (cpuaddr)CFE_PSP_ReservedMemoryMap.VolatileDiskMemory.BlockPtr;
    *SizeOfVolDisk = CFE_PSP_ReservedMemoryMap.VolatileDiskMemory.BlockSize;
    return CFE_PSP_SUCCESS;
}

static size_t CFE_PSP_AlignSize(size_t Size)
{
    return (Size + CFE_PSP_MEMALIGN_MASK) & ~CFE_PSP_MEMALIGN_MASK;
}

/* Lays out the reserved memory blocks in the devicetree memory region */
void CFE_PSP_SetupReservedMemoryMap(void)
{
    CFE_PSP_ZephyrReservedAreaFixedLayout_t *FixedPtr;
    cpuaddr                                  ReservedMemoryAddr;
    size_t                                   FixedSize;
    size_t                                   ResetSize;
    size_t                                   CDSSize;
    size_t                                   UserReservedSize;
    size_t                                   VolatileDiskSize;
    size_t                                   RequiredSize;
    mm_reg_t                                 ReservedMemVirt;

    FixedSize        = CFE_PSP_AlignSize(sizeof(CFE_PSP_ZephyrReservedAreaFixedLayout_t));
    ResetSize        = CFE_PSP_AlignSize(CFE_PSP_RESET_AREA_SIZE);
    VolatileDiskSize = CFE_PSP_AlignSize((size_t)CFE_PSP_RAM_DISK_SECTOR_SIZE * CFE_PSP_RAM_DISK_NUM_SECTORS);
    CDSSize          = CFE_PSP_AlignSize(CFE_PSP_CDS_SIZE);
    UserReservedSize = CFE_PSP_AlignSize(CFE_PSP_USER_RESERVED_SIZE);

    RequiredSize = FixedSize + ResetSize + VolatileDiskSize + CDSSize + UserReservedSize;

    if (RequiredSize > sizeof(CFE_PSP_ZephyrReservedMem))
    {
        OS_printf("CFE_PSP: Error: %u bytes of reserved memory required, %s has %u\n", (unsigned int)RequiredSize,
                  DT_NODE_FULL_NAME(CFE_PSP_RESERVED_MEM_NODE), (unsigned int)sizeof(CFE_PSP_ZephyrReservedMem));
        CFE_PSP_Panic(CFE_PSP_ERROR);
    }

#ifdef DEVICE_MMIO_IS_IN_RAM
    /* An MMU maps only the kernel image, which ends before the memory region sections. */
    device_map(&ReservedMemVirt, (uintptr_t)CFE_PSP_ZephyrReservedMem, sizeof(CFE_PSP_ZephyrReservedMem),
               K_MEM_CACHE_WB);
#else
    ReservedMemVirt = (mm_reg_t)CFE_PSP_ZephyrReservedMem;
#endif

    CFE_PSP_ZephyrReservedMemBlock.BlockPtr  = (void *)ReservedMemVirt;
    CFE_PSP_ZephyrReservedMemBlock.BlockSize = RequiredSize;
    ReservedMemoryAddr                       = (cpuaddr)ReservedMemVirt;

    OS_printf("CFE_PSP: Using %u bytes of PSP reserved memory at: 0x%08lX\n", (unsigned int)RequiredSize,
              (unsigned long)ReservedMemoryAddr);

    FixedPtr = (CFE_PSP_ZephyrReservedAreaFixedLayout_t *)ReservedMemoryAddr;

    CFE_PSP_ReservedMemoryMap.BootPtr             = &FixedPtr->BootRecord;
    CFE_PSP_ReservedMemoryMap.ExceptionStoragePtr = &FixedPtr->ExceptionStorage;
    ReservedMemoryAddr += FixedSize;

    CFE_PSP_ReservedMemoryMap.ResetMemory.BlockPtr  = (void *)ReservedMemoryAddr;
    CFE_PSP_ReservedMemoryMap.ResetMemory.BlockSize = CFE_PSP_RESET_AREA_SIZE;
    ReservedMemoryAddr += ResetSize;

    CFE_PSP_ReservedMemoryMap.VolatileDiskMemory.BlockPtr = (void *)ReservedMemoryAddr;
    CFE_PSP_ReservedMemoryMap.VolatileDiskMemory.BlockSize =
        CFE_PSP_RAM_DISK_SECTOR_SIZE * CFE_PSP_RAM_DISK_NUM_SECTORS;
    ReservedMemoryAddr += VolatileDiskSize;

    CFE_PSP_ReservedMemoryMap.CDSMemory.BlockPtr  = (void *)ReservedMemoryAddr;
    CFE_PSP_ReservedMemoryMap.CDSMemory.BlockSize = CFE_PSP_CDS_SIZE;
    ReservedMemoryAddr += CDSSize;

    CFE_PSP_ReservedMemoryMap.UserReservedMemory.BlockPtr  = (void *)ReservedMemoryAddr;
    CFE_PSP_ReservedMemoryMap.UserReservedMemory.BlockSize = CFE_PSP_USER_RESERVED_SIZE;

    /*
     * Set up the "RAM" entry in the memory table so that
     * CFE_PSP_ValidateMemRange() works as intended.
     */
    CFE_PSP_MemRangeSet(0, CFE_PSP_MEM_RAM, 0, SIZE_MAX, CFE_PSP_MEM_SIZE_DWORD, CFE_PSP_MEM_ATTR_READWRITE);
}

/* Clears the reserved memory on a power-on reset and arms the boot record */
int32 CFE_PSP_InitProcessorReservedMemory(uint32 RestartType)
{
    if (RestartType != CFE_PSP_RST_TYPE_PROCESSOR)
    {
        OS_printf("CFE_PSP: Clearing Processor Reserved Memory.\n");
        memset(CFE_PSP_ZephyrReservedMemBlock.BlockPtr, 0, CFE_PSP_ZephyrReservedMemBlock.BlockSize);
    }

    /* Until CFE_PSP_Restart says otherwise, a reset that keeps the memory has no known cause. */
    CFE_PSP_ReservedMemoryMap.BootPtr->NextResetType    = CFE_PSP_RST_TYPE_PROCESSOR;
    CFE_PSP_ReservedMemoryMap.BootPtr->NextResetSubtype = CFE_PSP_RST_SUBTYPE_UNDEFINED_RESET;
    CFE_PSP_ReservedMemoryMap.BootPtr->ValidityFlag     = CFE_PSP_BOOTRECORD_VALID;

    return CFE_PSP_SUCCESS;
}

/* The reserved memory is static; there is nothing to release. */
void CFE_PSP_DeleteProcessorReservedMemory(void)
{
}

int32 CFE_PSP_GetKernelTextSegmentInfo(cpuaddr *PtrToKernelSegment, uint32 *SizeOfKernelSegment)
{
    if (SizeOfKernelSegment == NULL || PtrToKernelSegment == NULL)
    {
        return CFE_PSP_ERROR;
    }

#ifdef CONFIG_ARCH_POSIX
    /* The host linker lays out the image and defines no text region symbols. */
    *PtrToKernelSegment  = 0;
    *SizeOfKernelSegment = 0;
    return CFE_PSP_ERROR_NOT_IMPLEMENTED;
#else
    /* Kernel and cFE share one image. */
    *PtrToKernelSegment  = (cpuaddr)__text_region_start;
    *SizeOfKernelSegment = (uint32)(__text_region_end - __text_region_start);
    return CFE_PSP_SUCCESS;
#endif
}

int32 CFE_PSP_GetCFETextSegmentInfo(cpuaddr *PtrToCFESegment, uint32 *SizeOfCFESegment)
{
    return CFE_PSP_GetKernelTextSegmentInfo(PtrToCFESegment, SizeOfCFESegment);
}
