/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

#include "common_types.h"
#include "osapi.h"

#include "cfe_psp.h"
#include "cfe_psp_config.h"
#include "cfe_psp_exceptionstorage_types.h"
#include "cfe_psp_exceptionstorage_api.h"

void CFE_PSP_AttachExceptions(void)
{
    /* Exceptions are not yet captured; this only resets the log. */
    CFE_PSP_Exception_Reset();
}

int32 CFE_PSP_ExceptionGetSummary_Impl(const CFE_PSP_Exception_LogData_t *Buffer, char *ReasonBuf, uint32 ReasonSize)
{
    return CFE_PSP_ERROR_NOT_IMPLEMENTED;
}

void CFE_PSP_SetDefaultExceptionEnvironment(void)
{
}
