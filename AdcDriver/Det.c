
/*******************************************************************************
 * File:        Det.c
 * Module:      Default Error Tracer (DET)
 * Description: Simple DET: stores reported errors in RAM so they can be
 *              inspected in the debugger (watch Det_ErrorLog / Det_RuntimeLog)
 * Platform:    AUTOSAR Classic Platform
 ******************************************************************************/

#include "Det.h"
#include "Det_Cfg.h"

#define DET_VENDOR_ID             0U
#define DET_SW_MAJOR_VERSION      1U
#define DET_SW_MINOR_VERSION      1U
#define DET_SW_PATCH_VERSION      0U

typedef struct
{
    uint16 ModuleId;
    uint8  InstanceId;
    uint8  ApiId;
    uint8  ErrorId;

} Det_ErrorInfoType;

/* Two separate logs - set a breakpoint in the report functions or watch these */
static Det_ErrorInfoType Det_ErrorLog[DET_MAX_ERROR_COUNT];
static Det_ErrorInfoType Det_RuntimeLog[DET_MAX_ERROR_COUNT];
static uint16  Det_ErrorCount   = 0U;
static uint16  Det_RuntimeCount = 0U;
static boolean Det_Initialized  = FALSE;


void Det_Init(void)
{
    Det_ErrorCount   = 0U;
    Det_RuntimeCount = 0U;
    Det_Initialized  = TRUE;
}

static Std_ReturnType Det_Store(Det_ErrorInfoType* Log, uint16* Count,
                                uint16 ModuleId, uint8 InstanceId,
                                uint8 ApiId, uint8 ErrorId)
{
    if ((Det_Initialized == FALSE) || (*Count >= DET_MAX_ERROR_COUNT))
    {
        return E_NOT_OK;
    }
    Log[*Count].ModuleId   = ModuleId;
    Log[*Count].InstanceId = InstanceId;
    Log[*Count].ApiId      = ApiId;
    Log[*Count].ErrorId    = ErrorId;
    (*Count)++;
    return E_OK;
}

Std_ReturnType Det_ReportError(uint16 ModuleId, uint8 InstanceId,
                               uint8 ApiId, uint8 ErrorId)
{
    return Det_Store(Det_ErrorLog, &Det_ErrorCount, ModuleId, InstanceId, ApiId, ErrorId);
}

Std_ReturnType Det_ReportRuntimeError(uint16 ModuleId, uint8 InstanceId,
                                      uint8 ApiId, uint8 ErrorId)
{
    return Det_Store(Det_RuntimeLog, &Det_RuntimeCount, ModuleId, InstanceId, ApiId, ErrorId);
}

void Det_GetVersionInfo(Std_VersionInfoType* VersionInfoPtr)
{
    if (VersionInfoPtr == NULL_PTR)
    {
        return;
    }
    VersionInfoPtr->vendorID         = DET_VENDOR_ID;
    VersionInfoPtr->moduleID         = DET_MODULE_ID;
    VersionInfoPtr->sw_major_version = DET_SW_MAJOR_VERSION;
    VersionInfoPtr->sw_minor_version = DET_SW_MINOR_VERSION;
    VersionInfoPtr->sw_patch_version = DET_SW_PATCH_VERSION;
}

uint16 Det_GetErrorCount(void)        { return Det_ErrorCount; }
uint16 Det_GetRuntimeErrorCount(void) { return Det_RuntimeCount; }

static Std_ReturnType Det_GetLast(const Det_ErrorInfoType* Log, uint16 Count,
                                  uint16* ModuleId, uint8* ApiId, uint8* ErrorId)
{
    if ((Count == 0U) || (ModuleId == NULL_PTR) || (ApiId == NULL_PTR) || (ErrorId == NULL_PTR))
    {
        return E_NOT_OK;
    }
    *ModuleId = Log[Count - 1U].ModuleId;
    *ApiId    = Log[Count - 1U].ApiId;
    *ErrorId  = Log[Count - 1U].ErrorId;
    return E_OK;
}

Std_ReturnType Det_GetLastError(uint16* ModuleId, uint8* ApiId, uint8* ErrorId)
{
    return Det_GetLast(Det_ErrorLog, Det_ErrorCount, ModuleId, ApiId, ErrorId);
}

Std_ReturnType Det_GetLastRuntimeError(uint16* ModuleId, uint8* ApiId, uint8* ErrorId)
{
    return Det_GetLast(Det_RuntimeLog, Det_RuntimeCount, ModuleId, ApiId, ErrorId);
}
