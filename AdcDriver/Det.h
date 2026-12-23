
/*******************************************************************************
 * File:        Det.h
 * Module:      Default Error Tracer (DET)
 * Description: Public interface of the AUTOSAR DET module (project stub)
 * Platform:    AUTOSAR Classic Platform
 *
 * CHANGE: Det_ReportRuntimeError added. The ADC SWS lists it as a
 * MANDATORY interface (SWS_Adc_00530) - runtime errors such as ADC_E_BUSY
 * must go there, not to Det_ReportError.
 ******************************************************************************/

#ifndef DET_H
#define DET_H

#include "Std_Types.h"

#define DET_MODULE_ID       15U
#define DET_INSTANCE_ID     0U

void Det_Init(void);

/* Development errors (only when <Module>DevErrorDetect = ON) */
Std_ReturnType Det_ReportError(uint16 ModuleId, uint8 InstanceId,
                               uint8 ApiId, uint8 ErrorId);

/* Runtime errors (always reported) */
Std_ReturnType Det_ReportRuntimeError(uint16 ModuleId, uint8 InstanceId,
                                      uint8 ApiId, uint8 ErrorId);

void Det_GetVersionInfo(Std_VersionInfoType* VersionInfoPtr);

/* Test/debug helpers (project-specific, not AUTOSAR): read the logs */
uint16 Det_GetErrorCount(void);
uint16 Det_GetRuntimeErrorCount(void);
Std_ReturnType Det_GetLastError(uint16* ModuleId, uint8* ApiId, uint8* ErrorId);
Std_ReturnType Det_GetLastRuntimeError(uint16* ModuleId, uint8* ApiId, uint8* ErrorId);

#endif /* DET_H */
