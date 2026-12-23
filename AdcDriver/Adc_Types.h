
/*******************************************************************************
 * File:        Adc_Types.h
 * Module:      ADC Driver
 * Description: ADC-specific data type definitions
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 *
 * All types here are defined in SWS ADC R25-11 chapter 8.2 (pages 42-51).
 * Only change versus the team's previous version: Adc_NotifyFuncType added
 * (needed for the group notification callback, SWS_Adc_00082/00084).
 ******************************************************************************/

#ifndef ADC_TYPES_H
#define ADC_TYPES_H

#include "Std_Types.h"

/*==============================================================================
 * ADC CHANNEL AND GROUP TYPES
 *============================================================================*/

/* Numeric ID of an ADC channel  (SWS_Adc_00506) */
typedef uint16 Adc_ChannelType;

/* Numeric ID of an ADC channel group  (SWS_Adc_00507, range 0..1023) */
typedef uint16 Adc_GroupType;

/* Type for storing converted ADC results  (SWS_Adc_00508)
 * TC397 EVADC standard conversions are 12-bit unsigned -> uint16 is enough.
 */
typedef uint16 Adc_ValueGroupType;


/*==============================================================================
 * ADC GROUP STATUS  (SWS_Adc_00513)
 *============================================================================*/

typedef enum
{
    ADC_IDLE             = 0x00,
    ADC_BUSY             = 0x01,
    ADC_COMPLETED        = 0x02,
    ADC_STREAM_COMPLETED = 0x03

} Adc_StatusType;


/*==============================================================================
 * ADC TRIGGER SOURCE  (SWS_Adc_00514)
 *============================================================================*/

typedef enum
{
    ADC_TRIGG_SRC_SW = 0x00,
    ADC_TRIGG_SRC_HW = 0x01

} Adc_TriggerSourceType;


/*==============================================================================
 * ADC CONVERSION MODE  (SWS_Adc_00515)
 *============================================================================*/

typedef enum
{
    ADC_CONV_MODE_ONESHOT     = 0x00,
    ADC_CONV_MODE_CONTINUOUS  = 0x01

} Adc_GroupConvModeType;


/*==============================================================================
 * ADC CONFIGURATION TYPES  (SWS_Adc_00509 ... 00518)
 *============================================================================*/

typedef uint32 Adc_PrescaleType;
typedef uint32 Adc_ConversionTimeType;
typedef uint32 Adc_SamplingTimeType;
typedef uint8  Adc_ResolutionType;
typedef uint8  Adc_GroupDefType;
typedef uint8  Adc_GroupPriorityType;
typedef uint8  Adc_StreamNumSampleType;


/*==============================================================================
 * ADC STREAMING CONFIGURATION  (SWS_Adc_00519)
 *============================================================================*/

typedef enum
{
    ADC_STREAM_BUFFER_LINEAR   = 0x00,
    ADC_STREAM_BUFFER_CIRCULAR = 0x01

} Adc_StreamBufferModeType;


/*==============================================================================
 * ADC GROUP ACCESS MODE  (SWS_Adc_00528)
 *============================================================================*/

typedef enum
{
    ADC_ACCESS_MODE_SINGLE    = 0x00,
    ADC_ACCESS_MODE_STREAMING = 0x01

} Adc_GroupAccessModeType;


/*==============================================================================
 * ADC HARDWARE TRIGGER CONFIGURATION  (SWS_Adc_00520, 00521)
 *============================================================================*/

typedef enum
{
    ADC_HW_TRIG_RISING_EDGE  = 0x00,
    ADC_HW_TRIG_FALLING_EDGE = 0x01,
    ADC_HW_TRIG_BOTH_EDGES   = 0x02

} Adc_HwTriggerSignalType;

typedef uint32 Adc_HwTriggerTimerType;


/*==============================================================================
 * ADC PRIORITY IMPLEMENTATION  (SWS_Adc_00522)
 *============================================================================*/

typedef enum
{
    ADC_PRIORITY_NONE  = 0x00,
    ADC_PRIORITY_HW    = 0x01,
    ADC_PRIORITY_HW_SW = 0x02

} Adc_PriorityImplementationType;


/*==============================================================================
 * ADC GROUP REPLACEMENT  (SWS_Adc_00523)
 *============================================================================*/

typedef enum
{
    ADC_GROUP_REPL_ABORT_RESTART  = 0x00,
    ADC_GROUP_REPL_SUSPEND_RESUME = 0x01

} Adc_GroupReplacementType;


/*==============================================================================
 * ADC CHANNEL RANGE SELECTION  (SWS_Adc_00524)
 *============================================================================*/

typedef enum
{
    ADC_RANGE_UNDER_LOW = 0x00,
    ADC_RANGE_BETWEEN,
    ADC_RANGE_OVER_HIGH,
    ADC_RANGE_ALWAYS,
    ADC_RANGE_NOT_UNDER_LOW,
    ADC_RANGE_NOT_BETWEEN,
    ADC_RANGE_NOT_OVER_HIGH

} Adc_ChannelRangeSelectType;


/*==============================================================================
 * ADC RESULT ALIGNMENT  (SWS_Adc_00525)
 *============================================================================*/

typedef enum
{
    ADC_ALIGN_LEFT  = 0x00,
    ADC_ALIGN_RIGHT = 0x01

} Adc_ResultAlignmentType;


/*==============================================================================
 * ADC POWER STATE  (SWS_Adc_00526, 00527)
 *============================================================================*/

typedef uint8 Adc_PowerStateType;

#define ADC_FULL_POWER 0x00U

typedef enum
{
    ADC_SERVICE_ACCEPTED       = 0x00,
    ADC_NOT_INIT               = 0x01,
    ADC_SEQUENCE_ERROR         = 0x02,
    ADC_HW_FAILURE             = 0x03,
    ADC_POWER_STATE_NOT_SUPP   = 0x04,
    ADC_TRANS_NOT_POSSIBLE     = 0x05

} Adc_PowerStateRequestResultType;


/*==============================================================================
 * GROUP NOTIFICATION CALLBACK  (SWS_Adc_00082, 00084, 00085)  [NEW]
 *
 * Signature of IoHwAb_AdcNotification<#groupID>: void f(void).
 * One pointer per group lives in the group configuration; it may be NULL_PTR.
 *============================================================================*/

typedef void (*Adc_NotifyFuncType)(void);


#endif /* ADC_TYPES_H */
