
/*******************************************************************************
 * File:        Std_Types.h
 * Module:      Standard Types
 * Description: Common AUTOSAR standard data types and definitions
 * MCU:         Infineon AURIX TC397
 * Compiler:    TASKING TriCore
 * Standard:    AUTOSAR Classic Platform
 ******************************************************************************/

#ifndef STD_TYPES_H
#define STD_TYPES_H

#include "Platform_Types.h"

#define E_OK        0U
#define E_NOT_OK    1U
typedef uint8 Std_ReturnType;

#ifndef TRUE
#define TRUE        1U
#endif
#ifndef FALSE
#define FALSE       0U
#endif

#define STD_ON      1U
#define STD_OFF     0U

#define STD_HIGH    1U
#define STD_LOW     0U
#define STD_ACTIVE  1U
#define STD_IDLE    0U

#ifndef NULL_PTR
#define NULL_PTR    ((void*)0)
#endif

typedef struct
{
    uint16 vendorID;
    uint16 moduleID;
    uint8 sw_major_version;
    uint8 sw_minor_version;
    uint8 sw_patch_version;

} Std_VersionInfoType;

#endif /* STD_TYPES_H */
