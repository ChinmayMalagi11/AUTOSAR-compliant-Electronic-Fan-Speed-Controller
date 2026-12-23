
/*******************************************************************************
 * File:        Adc_Internal.h
 * Module:      ADC Driver
 * Description: Internal declarations shared by Adc.c and Adc_Arch.c.
 *              NOT for users of the driver.
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 ******************************************************************************/

#ifndef ADC_INTERNAL_H
#define ADC_INTERNAL_H

#include "Adc.h"
#include "Adc_PBcfg.h"


/*==============================================================================
 * ADC GROUP RUNTIME INFORMATION (one entry per configured group)
 *============================================================================*/

typedef struct
{
    Adc_StatusType      Status;                  /* AUTOSAR group state        */
    Adc_ValueGroupType* ResultBufferPtr;         /* set by SetupResultBuffer   */
    boolean             ResultBufferConfigured;  /* for ADC_E_BUFFER_UNINIT    */
    boolean             NotificationEnabled;     /* set by EnableGroupNotif.   */

} Adc_GroupRuntimeType;


/*==============================================================================
 * GLOBAL DRIVER STATE (defined in Adc.c)
 *============================================================================*/

extern const Adc_ConfigType*  Adc_ConfigPtr;
extern Adc_GroupRuntimeType   Adc_GroupRuntime[ADC_MAX_GROUPS];
extern boolean                Adc_DriverInitialized;


/*==============================================================================
 * CALLBACK FROM THE HARDWARE LAYER INTO THE AUTOSAR LAYER
 *
 * Called by the EVADC interrupt (Adc_Arch.c) when the hardware has finished
 * all channels of the group that is currently running on EVADC group
 * HwGroupId. Adc.c then copies results, updates the status and calls the
 * user notification. Keeping this in Adc.c means Adc_Arch.c never needs to
 * know about AUTOSAR states or callbacks.
 *============================================================================*/

void Adc_Internal_ConversionCompleteHandler(uint8 HwGroupId);

#endif /* ADC_INTERNAL_H */
