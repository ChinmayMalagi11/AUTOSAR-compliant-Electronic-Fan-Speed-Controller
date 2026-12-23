
/*******************************************************************************
 * File:        Adc.c
 * Module:      ADC MCAL Driver
 * Description: AUTOSAR ADC API implementation (hardware independent part)
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 *
 * This file contains NO register accesses. It implements AUTOSAR behaviour
 * (parameter checks, DET, group state machine, notification) and calls
 * Adc_Arch_xxx() for anything that touches the EVADC.
 *
 * Requirement IDs in comments refer to AUTOSAR_CP_SWS_ADCDriver R25-11.
 *
 * Supported configuration in this milestone:
 *   software trigger, one-shot conversion, single access mode,
 *   no priority mechanism, no queuing  (= what the fan project needs).
 * Other configurations are rejected by Adc_Init().
 ******************************************************************************/

/*==============================================================================
 * REQUIRED HEADER FILES
 *============================================================================*/

#include "Adc.h"
#include "Adc_Internal.h"
#include "Adc_Arch.h"
#include "Adc_PBcfg.h"
#include "Adc_Cfg.h"
#include "Det.h"


/*==============================================================================
 * GLOBAL RUNTIME VARIABLES
 *============================================================================*/

const Adc_ConfigType*  Adc_ConfigPtr = NULL_PTR;
Adc_GroupRuntimeType   Adc_GroupRuntime[ADC_MAX_GROUPS];
boolean                Adc_DriverInitialized = FALSE;

/* Which configured group is currently converting on each HW unit.
 * SWS_Adc_00280: only one group per HW unit at a time. */
#define ADC_NO_GROUP   0xFFU
static uint8 Adc_HwUnitActiveGroup[ADC_MAX_HW_UNITS];


/*==============================================================================
 * INTERNAL: ERROR REPORTING
 *
 * Development errors (SWS_Adc_91005) -> Det_ReportError, only if
 *   ADC_DEV_ERROR_DETECT is ON.
 * Runtime errors (SWS_Adc_91006, e.g. ADC_E_BUSY) -> Det_ReportRuntimeError,
 *   ALWAYS (it is a mandatory interface, SWS_Adc_00530).
 *============================================================================*/

#if (ADC_DEV_ERROR_DETECT == STD_ON)
static void Adc_ReportDevError(uint8 ApiId, uint8 ErrorId)
{
    (void)Det_ReportError(ADC_MODULE_ID, ADC_INSTANCE_ID, ApiId, ErrorId);
}
#endif

static void Adc_ReportRuntimeError(uint8 ApiId, uint8 ErrorId)
{
    (void)Det_ReportRuntimeError(ADC_MODULE_ID, ADC_INSTANCE_ID, ApiId, ErrorId);
}


/*==============================================================================
 * INTERNAL: FIND GROUP INDEX  (unchanged logic from the team's version)
 * Maps the AUTOSAR group ID to the index in the configuration array.
 *============================================================================*/

static Std_ReturnType Adc_FindGroupIndex(Adc_GroupType Group, uint8* IndexPtr)
{
    uint8 index;

    if ((Adc_ConfigPtr == NULL_PTR) || (IndexPtr == NULL_PTR) ||
        (Adc_ConfigPtr->GroupConfigPtr == NULL_PTR))
    {
        return E_NOT_OK;
    }

    for (index = 0U; index < Adc_ConfigPtr->NumGroups; index++)
    {
        if (Adc_ConfigPtr->GroupConfigPtr[index].GroupId == Group)
        {
            *IndexPtr = index;
            return E_OK;
        }
    }
    return E_NOT_OK;
}


/*==============================================================================
 * INTERNAL: FIND HW UNIT INDEX for an EVADC group number
 *============================================================================*/

static Std_ReturnType Adc_FindHwUnitIndex(const Adc_ConfigType* CfgPtr,
                                          uint8 HwGroupId, uint8* IndexPtr)
{
    uint8 u;

    for (u = 0U; u < CfgPtr->NumHwUnits; u++)
    {
        if (CfgPtr->HwUnitConfigPtr[u].HwGroupId == HwGroupId)
        {
            *IndexPtr = u;
            return E_OK;
        }
    }
    return E_NOT_OK;
}


/*==============================================================================
 * INTERNAL: RESET RUNTIME  (SWS_Adc_00307 all groups IDLE,
 *                           SWS_Adc_00077 notifications disabled)
 *============================================================================*/

static void Adc_ResetRuntime(void)
{
    uint8 i;

    for (i = 0U; i < ADC_MAX_GROUPS; i++)
    {
        Adc_GroupRuntime[i].Status                 = ADC_IDLE;
        Adc_GroupRuntime[i].ResultBufferPtr        = NULL_PTR;
        Adc_GroupRuntime[i].ResultBufferConfigured = FALSE;
        Adc_GroupRuntime[i].NotificationEnabled    = FALSE;
    }

    for (i = 0U; i < ADC_MAX_HW_UNITS; i++)
    {
        Adc_HwUnitActiveGroup[i] = ADC_NO_GROUP;
    }
}


/*==============================================================================
 * INTERNAL: VALIDATE CONFIGURATION
 * Checks the configuration against what this driver supports, BEFORE any
 * hardware is touched. Returns E_NOT_OK if something cannot work.
 *============================================================================*/

static Std_ReturnType Adc_ValidateConfig(const Adc_ConfigType* CfgPtr)
{
    uint8 g;
    uint8 c;
    uint8 unitIdx;

    if ((CfgPtr->GroupConfigPtr == NULL_PTR) || (CfgPtr->HwUnitConfigPtr == NULL_PTR) ||
        (CfgPtr->NumGroups == 0U)  || (CfgPtr->NumGroups  > ADC_MAX_GROUPS) ||
        (CfgPtr->NumHwUnits == 0U) || (CfgPtr->NumHwUnits > ADC_MAX_HW_UNITS))
    {
        return E_NOT_OK;
    }

    for (g = 0U; g < CfgPtr->NumGroups; g++)
    {
        const Adc_GroupConfigType* grp = &CfgPtr->GroupConfigPtr[g];

        /* SWS_Adc_00091: at least one channel; HW queue limit */
        if ((grp->ChannelConfigPtr == NULL_PTR) || (grp->NumChannels == 0U) ||
            (grp->NumChannels > ADC_MAX_CHANNELS_PER_GROUP))
        {
            return E_NOT_OK;
        }

        /* Milestone scope: SW trigger, one-shot, single access only */
        if ((grp->TriggerSource  != ADC_TRIGG_SRC_SW)      ||
            (grp->ConversionMode != ADC_CONV_MODE_ONESHOT) ||
            (grp->AccessMode     != ADC_ACCESS_MODE_SINGLE))
        {
            return E_NOT_OK;
        }

        /* SWS_Adc_00277: all channels of a group on the same HW unit,
         * and that HW unit must be configured */
        for (c = 0U; c < grp->NumChannels; c++)
        {
            if (grp->ChannelConfigPtr[c].HwGroupId != grp->ChannelConfigPtr[0].HwGroupId)
            {
                return E_NOT_OK;
            }
        }
        if (Adc_FindHwUnitIndex(CfgPtr, grp->ChannelConfigPtr[0].HwGroupId, &unitIdx) != E_OK)
        {
            return E_NOT_OK;
        }
    }
    return E_OK;
}


/*==============================================================================
 * API 1: Adc_Init   (SWS_Adc_00365, Service ID 0x00)
 *
 * SWS_Adc_00054  initialise HW and driver from ConfigPtr
 * SWS_Adc_00056  only configured resources are touched
 * SWS_Adc_00077  notifications disabled
 * SWS_Adc_00307  all groups ADC_IDLE
 * SWS_Adc_00107  ADC_E_ALREADY_INITIALIZED if called twice
 *============================================================================*/

void Adc_Init(const Adc_ConfigType* ConfigPtr)
{
    uint8 i;

#if (ADC_DEV_ERROR_DETECT == STD_ON)
    if (Adc_DriverInitialized == TRUE)
    {
        Adc_ReportDevError(ADC_INIT_API_ID, ADC_E_ALREADY_INITIALIZED);
        return;
    }

    /* R25-11 defines no error code for a NULL config in Variant PB.
     * Implementation choice: report ADC_E_PARAM_POINTER (0x14). */
    if (ConfigPtr == NULL_PTR)
    {
        Adc_ReportDevError(ADC_INIT_API_ID, ADC_E_PARAM_POINTER);
        return;
    }
#else
    if ((Adc_DriverInitialized == TRUE) || (ConfigPtr == NULL_PTR))
    {
        return;
    }
#endif

    /* Reject unsupported configurations before touching hardware */
    if (Adc_ValidateConfig(ConfigPtr) != E_OK)
    {
        return;
    }

    /* ---- Hardware: order from TC3xx UM Part 2, 32.15.4 ------------------ */

    /* 1+2: phase synchronizer, EVADC module clock */
    if (Adc_Arch_InitModule() != E_OK)
    {
        return;
    }

    /* 3: each configured EVADC group (analog on, arbiter, queue, interrupt) */
    for (i = 0U; i < ConfigPtr->NumHwUnits; i++)
    {
        if (Adc_Arch_InitHwUnit(&ConfigPtr->HwUnitConfigPtr[i]) != E_OK)
        {
            return;
        }
    }

    /* 4: channel control registers of each AUTOSAR group */
    for (i = 0U; i < ConfigPtr->NumGroups; i++)
    {
        if (Adc_Arch_ConfigGroupChannels(&ConfigPtr->GroupConfigPtr[i]) != E_OK)
        {
            return;
        }
    }

    /* 5: start-up calibration, wait until finished */
    if (Adc_Arch_Calibrate(ConfigPtr->HwUnitConfigPtr, ConfigPtr->NumHwUnits) != E_OK)
    {
        return;
    }

    /* ---- Software state ------------------------------------------------- */
    Adc_ResetRuntime();
    Adc_ConfigPtr         = ConfigPtr;
    Adc_DriverInitialized = TRUE;
}


/*==============================================================================
 * API 2: Adc_SetupResultBuffer   (SWS_Adc_91000, Service ID 0x0C)
 *
 * SWS_Adc_00420  store the buffer start address for the group
 * SWS_Adc_00434  ADC_E_UNINIT          (development)
 * SWS_Adc_00423  ADC_E_PARAM_GROUP     (development)
 * SWS_Adc_00457  ADC_E_PARAM_POINTER   (development)
 * SWS_Adc_00433  ADC_E_BUSY if group not ADC_IDLE (runtime)
 *
 * HARDWARE NOTE: AUTOSAR asks for no register write here, and none is
 * needed. EVADC writes results into its own registers GxRESy; the driver
 * copies them into this buffer when the group completes (interrupt, see
 * Adc_Internal_ConversionCompleteHandler). The link between hardware and
 * buffer is the stored pointer + the GxCHCTRy.RESREG setting done in Adc_Init.
 *============================================================================*/

Std_ReturnType Adc_SetupResultBuffer(Adc_GroupType Group,
                                     Adc_ValueGroupType* DataBufferPtr)
{
    uint8 index;
    Std_ReturnType ret = E_NOT_OK;

#if (ADC_DEV_ERROR_DETECT == STD_ON)
    if (Adc_DriverInitialized == FALSE)
    {
        Adc_ReportDevError(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_UNINIT);
        return E_NOT_OK;
    }
    if (Adc_FindGroupIndex(Group, &index) != E_OK)
    {
        Adc_ReportDevError(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_PARAM_GROUP);
        return E_NOT_OK;
    }
    if (DataBufferPtr == NULL_PTR)
    {
        Adc_ReportDevError(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_PARAM_POINTER);
        return E_NOT_OK;
    }
#else
    if ((Adc_DriverInitialized == FALSE) || (DataBufferPtr == NULL_PTR) ||
        (Adc_FindGroupIndex(Group, &index) != E_OK))
    {
        return E_NOT_OK;
    }
#endif

    /* Status is also changed by the ISR -> check and write atomically */
    Adc_Arch_EnterCritical();

    if (Adc_GroupRuntime[index].Status != ADC_IDLE)
    {
        Adc_Arch_ExitCritical();
        Adc_ReportRuntimeError(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_BUSY);
        return E_NOT_OK;
    }

    Adc_GroupRuntime[index].ResultBufferPtr        = DataBufferPtr;
    Adc_GroupRuntime[index].ResultBufferConfigured = TRUE;
    ret = E_OK;

    Adc_Arch_ExitCritical();

    return ret;
}


/*==============================================================================
 * API 3: Adc_StartGroupConversion   (SWS_Adc_00367, Service ID 0x02)
 *
 * SWS_Adc_00061  start conversion of all group channels
 * SWS_Adc_00431  results stored from the buffer base address (our copy
 *                always starts at ResultBufferPtr[0] -> fulfilled)
 * SWS_Adc_00156  does NOT enable notification
 * SWS_Adc_00294  ADC_E_UNINIT           (development)
 * SWS_Adc_00125  ADC_E_PARAM_GROUP      (development)
 * SWS_Adc_00133  ADC_E_WRONG_TRIGG_SRC  (development)
 * SWS_Adc_00424  ADC_E_BUFFER_UNINIT    (development)
 * SWS_Adc_00426  ADC_E_BUSY (runtime): no priority, no queuing, and a group
 *                that can be implicitly stopped (our one-shot SW groups) is
 *                neither ADC_IDLE nor ADC_STREAM_COMPLETED
 *============================================================================*/

#if (ADC_ENABLE_START_STOP_GROUP_API == STD_ON)
void Adc_StartGroupConversion(Adc_GroupType Group)
{
    uint8 index;
    uint8 g;
    uint8 unitIdx;
    const Adc_GroupConfigType* grpCfg;

#if (ADC_DEV_ERROR_DETECT == STD_ON)
    if (Adc_DriverInitialized == FALSE)
    {
        Adc_ReportDevError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_UNINIT);
        return;
    }
    if (Adc_FindGroupIndex(Group, &index) != E_OK)
    {
        Adc_ReportDevError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_PARAM_GROUP);
        return;
    }
    if (Adc_ConfigPtr->GroupConfigPtr[index].TriggerSource != ADC_TRIGG_SRC_SW)
    {
        Adc_ReportDevError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_WRONG_TRIGG_SRC);
        return;
    }
    if (Adc_GroupRuntime[index].ResultBufferConfigured == FALSE)
    {
        Adc_ReportDevError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_BUFFER_UNINIT);
        return;
    }
#else
    if ((Adc_DriverInitialized == FALSE) || (Adc_FindGroupIndex(Group, &index) != E_OK) ||
        (Adc_GroupRuntime[index].ResultBufferConfigured == FALSE))
    {
        return;
    }
#endif

    grpCfg = &Adc_ConfigPtr->GroupConfigPtr[index];
    (void)Adc_FindHwUnitIndex(Adc_ConfigPtr, grpCfg->ChannelConfigPtr[0].HwGroupId, &unitIdx);

    Adc_Arch_EnterCritical();

    /* SWS_Adc_00426: any group still converting -> ADC_E_BUSY */
    for (g = 0U; g < Adc_ConfigPtr->NumGroups; g++)
    {
        if ((Adc_GroupRuntime[g].Status != ADC_IDLE) &&
            (Adc_GroupRuntime[g].Status != ADC_STREAM_COMPLETED))
        {
            Adc_Arch_ExitCritical();
            Adc_ReportRuntimeError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_BUSY);
            return;
        }
    }

    /* Mark BUSY *before* starting the hardware, so a very fast interrupt
     * always finds the group in the right state. */
    Adc_GroupRuntime[index].Status = ADC_BUSY;
    Adc_HwUnitActiveGroup[unitIdx] = index;

    if (Adc_Arch_StartGroupConversion(grpCfg) != E_OK)
    {
        /* hardware queue not empty -> undo and report busy */
        Adc_GroupRuntime[index].Status = ADC_IDLE;
        Adc_HwUnitActiveGroup[unitIdx] = ADC_NO_GROUP;
        Adc_Arch_ExitCritical();
        Adc_ReportRuntimeError(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_BUSY);
        return;
    }

    Adc_Arch_ExitCritical();
}
#endif


/*==============================================================================
 * API 4: Adc_EnableGroupNotification   (SWS_Adc_91003, Service ID 0x07)
 *
 * SWS_Adc_00057  enable the notification mechanism for the group
 * SWS_Adc_00100  available only if AdcGrpNotifCapability = ON
 * SWS_Adc_00299  ADC_E_UNINIT            (development)
 * SWS_Adc_00130  ADC_E_PARAM_GROUP       (development)
 * SWS_Adc_00165  ADC_E_NOTIF_CAPABILITY if callback pointer is NULL
 *
 * HARDWARE NOTE: the EVADC source event and the SRC interrupt node are
 * enabled once in Adc_Init and stay enabled, because the driver needs the
 * completion interrupt anyway to copy results and set ADC_STREAM_COMPLETED,
 * even when no notification is wanted. This API therefore only switches
 * whether that interrupt calls the user's callback. SWS_Adc_00416 (no
 * "old" notifications after re-enabling) is fulfilled automatically: the
 * flag is checked at the moment the interrupt happens.
 *============================================================================*/

#if (ADC_GRP_NOTIF_CAPABILITY == STD_ON)
void Adc_EnableGroupNotification(Adc_GroupType Group)
{
    uint8 index;

#if (ADC_DEV_ERROR_DETECT == STD_ON)
    if (Adc_DriverInitialized == FALSE)
    {
        Adc_ReportDevError(ADC_ENABLE_GROUP_NOTIFICATION_API_ID, ADC_E_UNINIT);
        return;
    }
    if (Adc_FindGroupIndex(Group, &index) != E_OK)
    {
        Adc_ReportDevError(ADC_ENABLE_GROUP_NOTIFICATION_API_ID, ADC_E_PARAM_GROUP);
        return;
    }
    if (Adc_ConfigPtr->GroupConfigPtr[index].NotificationPtr == NULL_PTR)
    {
        Adc_ReportDevError(ADC_ENABLE_GROUP_NOTIFICATION_API_ID, ADC_E_NOTIF_CAPABILITY);
        return;
    }
#else
    if ((Adc_DriverInitialized == FALSE) || (Adc_FindGroupIndex(Group, &index) != E_OK) ||
        (Adc_ConfigPtr->GroupConfigPtr[index].NotificationPtr == NULL_PTR))
    {
        return;
    }
#endif

    Adc_GroupRuntime[index].NotificationEnabled = TRUE;   /* single write: atomic */
}
#endif


/*==============================================================================
 * COMPLETION HANDLER - called from the EVADC interrupt (Adc_Arch.c)
 *
 * SWS_Adc_00078  ISR resets the flag (done in Adc_Arch.c) and calls the
 *                notification
 * SWS_Adc_00318  buffer element i = channel i of the group
 * SWS_Adc_00325  one-shot single access: status -> ADC_STREAM_COMPLETED
 *                (NOTE: the earlier VS Code simulation used ADC_COMPLETED,
 *                 which per SWS_Adc_00224 means "not the final round")
 * SWS_Adc_00060/00083  call notification only if configured AND enabled
 *============================================================================*/

void Adc_Internal_ConversionCompleteHandler(uint8 HwGroupId)
{
    uint8 unitIdx;
    uint8 grpIdx;
    const Adc_GroupConfigType* grpCfg;

    if ((Adc_DriverInitialized == FALSE) ||
        (Adc_FindHwUnitIndex(Adc_ConfigPtr, HwGroupId, &unitIdx) != E_OK))
    {
        return;     /* spurious interrupt */
    }

    grpIdx = Adc_HwUnitActiveGroup[unitIdx];
    if ((grpIdx == ADC_NO_GROUP) || (Adc_GroupRuntime[grpIdx].Status != ADC_BUSY))
    {
        return;     /* nothing was running - ignore */
    }

    grpCfg = &Adc_ConfigPtr->GroupConfigPtr[grpIdx];

    /* copy hardware results GxRESy -> application buffer */
    Adc_Arch_ReadGroupResults(grpCfg, Adc_GroupRuntime[grpIdx].ResultBufferPtr);

    Adc_GroupRuntime[grpIdx].Status = ADC_STREAM_COMPLETED;
    Adc_HwUnitActiveGroup[unitIdx]  = ADC_NO_GROUP;

    if ((Adc_GroupRuntime[grpIdx].NotificationEnabled == TRUE) &&
        (grpCfg->NotificationPtr != NULL_PTR))
    {
        grpCfg->NotificationPtr();
    }
}

/*******************************************************************************
 * End of File
 ******************************************************************************/
