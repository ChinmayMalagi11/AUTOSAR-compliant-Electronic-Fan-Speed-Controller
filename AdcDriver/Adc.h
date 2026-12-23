
/*******************************************************************************
 * File:        Adc.h
 * Module:      ADC MCAL Driver
 * Description: Public interface of the AUTOSAR ADC MCAL Driver
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 *
 * This is the ONLY header an ADC user (IoHwAb, test code) includes.
 * Out-of-scope APIs are kept but switched off by Adc_Cfg.h, exactly as
 * AUTOSAR intends for optional APIs (SWS_Adc_00228, 00359, ...).
 ******************************************************************************/

#ifndef ADC_H
#define ADC_H

/*==============================================================================
 * REQUIRED HEADER FILES
 *============================================================================*/

#include "Std_Types.h"
#include "Adc_Types.h"
#include "Adc_Cfg.h"


/*==============================================================================
 * ADC CONFIGURATION TYPE  (SWS_Adc_00505 - content is implementation specific)
 * Members are defined in Adc_PBcfg.h.
 *============================================================================*/

typedef struct Adc_ConfigType Adc_ConfigType;

/* The configuration set to pass to Adc_Init() */
extern const Adc_ConfigType Adc_Config;


/*==============================================================================
 * IN-SCOPE APIs (assigned by mentor)
 *============================================================================*/

/* SWS_Adc_00365, Service ID 0x00 - Initializes the ADC hardware and driver. */
void Adc_Init(const Adc_ConfigType* ConfigPtr);

/* SWS_Adc_91000, Service ID 0x0C - Sets the result buffer of a group. */
Std_ReturnType Adc_SetupResultBuffer(Adc_GroupType Group,
                                     Adc_ValueGroupType* DataBufferPtr);

#if (ADC_ENABLE_START_STOP_GROUP_API == STD_ON)
/* SWS_Adc_00367, Service ID 0x02 - Starts conversion of a SW-triggered group. */
void Adc_StartGroupConversion(Adc_GroupType Group);
#endif

#if (ADC_GRP_NOTIF_CAPABILITY == STD_ON)
/* SWS_Adc_91003, Service ID 0x07 - Enables the group's notification callback. */
void Adc_EnableGroupNotification(Adc_GroupType Group);
#endif


/*==============================================================================
 * OUT-OF-SCOPE APIs (declared only if switched on in Adc_Cfg.h;
 * not implemented in this milestone)
 *============================================================================*/

#if (ADC_ENABLE_START_STOP_GROUP_API == STD_ON) && defined(ADC_STOP_GROUP_IMPLEMENTED)
void Adc_StopGroupConversion(Adc_GroupType Group);
#endif

#if (ADC_READ_GROUP_API == STD_ON)
Std_ReturnType Adc_ReadGroup(Adc_GroupType Group, Adc_ValueGroupType* DataBufferPtr);
#endif

#if (ADC_GET_GROUP_STATUS_API == STD_ON)
Adc_StatusType Adc_GetGroupStatus(Adc_GroupType Group);
#endif

#if (ADC_DEINIT_API == STD_ON)
void Adc_DeInit(void);
#endif

#if (ADC_VERSION_INFO_API == STD_ON)
void Adc_GetVersionInfo(Std_VersionInfoType* versioninfo);
#endif

#endif /* ADC_H */
