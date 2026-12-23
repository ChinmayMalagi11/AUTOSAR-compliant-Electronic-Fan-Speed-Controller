
/*******************************************************************************
 * File:        Adc_PBcfg.h
 * Module:      ADC MCAL Driver
 * Description: Post-build configuration structure DEFINITIONS
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 *
 * NOTE: the previous version of this file accidentally contained a copy of
 * Adc_Internal.h, so Adc_ConfigType / Adc_GroupConfigType /
 * Adc_ChannelConfigType were never defined. This is the real content.
 *
 * Adc.h only forward-declares "struct Adc_ConfigType" (SWS_Adc_00505 says
 * the content is implementation specific). The full layout lives here.
 ******************************************************************************/

#ifndef ADC_PBCFG_H
#define ADC_PBCFG_H

#include "Std_Types.h"
#include "Adc_Types.h"
#include "Adc_Cfg.h"

/*==============================================================================
 * SYMBOLIC NAMES  (SWS_Adc_00099: defined by the configuration)
 * IoHwAb uses these instead of raw numbers.
 *============================================================================*/

#define AdcConf_AdcGroup_FanInput          ((Adc_GroupType)0U)
#define AdcConf_AdcChannel_Potentiometer   ((Adc_ChannelType)0U)


/*==============================================================================
 * CHANNEL CONFIGURATION  (AdcChannel container, SWS 10.2.5)
 *============================================================================*/

typedef struct
{
    Adc_ChannelType  ChannelId;       /* logical AUTOSAR channel ID           */
    uint8            HwChannelId;     /* EVADC input channel y (0..7 primary) */
    uint8            HwGroupId;       /* EVADC group x (0..7 primary)         */
    uint8            ResultRegister;  /* GxRESy used for this channel (0..15) */
    uint8            InputClass;      /* GxICLASS0/1 selector (ICLSEL 0 or 1) */

} Adc_ChannelConfigType;


/*==============================================================================
 * GROUP CONFIGURATION  (AdcGroup container, SWS 10.2.5)
 *============================================================================*/

typedef struct
{
    Adc_GroupType                 GroupId;
    const Adc_ChannelConfigType*  ChannelConfigPtr;  /* channels, in group order */
    uint8                         NumChannels;
    Adc_TriggerSourceType         TriggerSource;     /* AdcGroupTriggSrc         */
    Adc_GroupConvModeType         ConversionMode;    /* AdcGroupConversionMode   */
    Adc_GroupAccessModeType       AccessMode;        /* AdcGroupAccessMode       */
    Adc_StreamBufferModeType      StreamBufferMode;  /* AdcStreamingBufferMode   */
    Adc_StreamNumSampleType       NumSamples;        /* AdcStreamingNumSamples   */
    Adc_NotifyFuncType            NotificationPtr;   /* AdcNotification [NEW]    */

} Adc_GroupConfigType;


/*==============================================================================
 * HW UNIT CONFIGURATION  (AdcHwUnit container, SWS 10.2.6)  [NEW]
 * One entry per EVADC converter group used.
 *============================================================================*/

typedef struct
{
    uint8   HwGroupId;        /* EVADC group x (AdcHwUnitId)                   */
    uint8   AnalogClockDiv;   /* GxANCFG.DIVA  (AdcPrescale) fADCI = fADC/(DIVA+1)
                                 for DIVA>=1; [P2] PDF p.1144                   */
    uint8   SampleTimeStcs;   /* GxICLASS0.STCS, coding [P2] Table 255         */

} Adc_HwUnitConfigType;


/*==============================================================================
 * TOP-LEVEL CONFIGURATION  (AdcConfigSet container)
 * The struct TAG must be "Adc_ConfigType" to match the forward
 * declaration in Adc.h.
 *============================================================================*/

struct Adc_ConfigType
{
    const Adc_GroupConfigType*    GroupConfigPtr;
    uint8                         NumGroups;
    const Adc_HwUnitConfigType*   HwUnitConfigPtr;
    uint8                         NumHwUnits;
};


/*==============================================================================
 * THE CONFIGURATION SET (defined in Adc_PBcfg.c)
 *============================================================================*/

extern const struct Adc_ConfigType Adc_Config;

#endif /* ADC_PBCFG_H */
