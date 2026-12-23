
/*******************************************************************************
 * File:        Adc_Cfg.h
 * Module:      ADC Driver Configuration
 * Description: Pre-compile-time configuration switches and identifiers
 * MCU:         Infineon AURIX TC397
 * Standard:    AUTOSAR Classic Platform R25-11
 *
 * WHAT CHANGED vs. the previous version and WHY:
 *  - Service IDs and error codes now match SWS ADC R25-11 exactly
 *    (8.3.x tables and 7.5.1/7.5.2). Two API IDs and most error values
 *    were different before (e.g. SetupResultBuffer is 0x0C, not 0x0B).
 *  - ADC_E_PARAM_CONFIG removed: it no longer exists in R25-11.
 *  - Out-of-scope APIs switched OFF (design doc: only 4 APIs in scope).
 *  - Hardware settings (clock dividers, interrupt priority) added.
 ******************************************************************************/

#ifndef ADC_CFG_H
#define ADC_CFG_H

#include "Std_Types.h"
#include "Adc_Types.h"

/*==============================================================================
 * MODULE IDENTIFICATION
 *============================================================================*/

#define ADC_MODULE_ID                       123U   /* AUTOSAR module ID of ADC  */
#define ADC_VENDOR_ID                       0U     /* student project: no vendor*/
#define ADC_INSTANCE_ID                     0U

#define ADC_SW_MAJOR_VERSION                1U
#define ADC_SW_MINOR_VERSION                1U
#define ADC_SW_PATCH_VERSION                0U


/*==============================================================================
 * GENERAL SWITCHES  (AdcGeneral container, SWS 10.2.2)
 *============================================================================*/

#define ADC_DEV_ERROR_DETECT                STD_ON   /* AdcDevErrorDetect      */
#define ADC_GRP_NOTIF_CAPABILITY            STD_ON   /* AdcGrpNotifCapability  */
#define ADC_ENABLE_START_STOP_GROUP_API     STD_ON   /* AdcEnableStartStopGroupApi */
#define ADC_HW_TRIGGER_API                  STD_OFF  /* AdcHwTriggerApi        */
#define ADC_ENABLE_QUEUING                  STD_OFF  /* AdcEnableQueuing       */
#define ADC_PRIORITY_IMPLEMENTATION         ADC_PRIORITY_NONE
#define ADC_RESULT_ALIGNMENT                ADC_ALIGN_RIGHT   /* value (enum) for C code */

/* Same setting as a preprocessor switch. NEEDED because "#if" cannot compare
 * enum names: the preprocessor replaces unknown names by 0, so
 * "#if (ADC_RESULT_ALIGNMENT == ADC_ALIGN_LEFT)" would be "0 == 0" = TRUE.
 * Keep both lines consistent. */
#define ADC_RESULT_ALIGN_LEFT               STD_OFF

/* Out of scope for this milestone (see ADC Architecture & Design doc) */
#define ADC_DEINIT_API                      STD_OFF
#define ADC_READ_GROUP_API                  STD_OFF
#define ADC_GET_GROUP_STATUS_API            STD_OFF
#define ADC_VERSION_INFO_API                STD_OFF


/*==============================================================================
 * SERVICE IDs  (SWS ADC R25-11, "Service ID [hex]" row of each API table)
 *============================================================================*/

#define ADC_INIT_API_ID                      0x00U  /* SWS_Adc_00365 */
#define ADC_START_GROUP_CONVERSION_API_ID    0x02U  /* SWS_Adc_00367 */
#define ADC_ENABLE_GROUP_NOTIFICATION_API_ID 0x07U  /* SWS_Adc_91003 */
#define ADC_SETUP_RESULT_BUFFER_API_ID       0x0CU  /* SWS_Adc_91000 */
#define ADC_ISR_API_ID                       0xF0U  /* project-specific, for ISR errors */


/*==============================================================================
 * DEVELOPMENT ERRORS  (SWS_Adc_91005)
 *============================================================================*/

#define ADC_E_UNINIT                        0x0AU
#define ADC_E_ALREADY_INITIALIZED           0x0DU
#define ADC_E_PARAM_POINTER                 0x14U
#define ADC_E_PARAM_GROUP                   0x15U
#define ADC_E_WRONG_CONV_MODE               0x16U
#define ADC_E_WRONG_TRIGG_SRC               0x17U
#define ADC_E_NOTIF_CAPABILITY              0x18U
#define ADC_E_BUFFER_UNINIT                 0x19U   /* spec table spells it ADE_E_ (typo) */

/*==============================================================================
 * RUNTIME ERRORS  (SWS_Adc_91006) - reported with Det_ReportRuntimeError
 *============================================================================*/

#define ADC_E_BUSY                          0x0BU
#define ADC_E_IDLE                          0x0CU


/*==============================================================================
 * DRIVER SIZING
 *============================================================================*/

#define ADC_MAX_GROUPS                      1U   /* AUTOSAR groups configured */
#define ADC_MAX_HW_UNITS                    1U   /* EVADC groups used         */

/* Primary EVADC groups (G0..G7) have 8 channels and an 8-entry queue
 * ([P2] GxCHCTRy x=0-7,y=0-7 PDF p.1174; QSR.FILL max 8 for primary, p.1158).
 * A one-shot group is loaded into the queue in one go, so 8 is the limit. */
#define ADC_MAX_CHANNELS_PER_GROUP          8U


/*==============================================================================
 * TC397 HARDWARE SETTINGS
 *============================================================================*/

/* Phase synchronizer divider ([P2] PHSCFG, PDF p.1111; Table 242 p.1113).
 * 7 -> fPHSYNC = fADC/8 = 20 MHz when fADC = 160 MHz.
 * Rule ([P2] 31.3.1): fADCI must equal fPHSYNC or 2 x fPHSYNC. */
#define ADC_PHSDIV                          7U

/* Interrupt priority (SRPN) of the EVADC Group 0 conversion-complete ISR.
 * Must be 1..255 on a CPU ([P1] SRC.SRPN note) and unique among all ISRs.
 * The ISR in Adc_Arch.c is bound to this same number. */
#define ADC_ISR_PRIORITY_G0                 10   /* plain literal: used in __interrupt() */

/* Timeouts for hardware polling loops (loop iterations, not microseconds).
 * They only exist so a hardware fault can never hang Adc_Init(). */
#define ADC_HW_TIMEOUT_LOOPS                100000UL

/* Busy-wait used for the ">= 5 us" analog wake-up pause ([P2] 32.15.4).
 * 20000 iterations is far longer than 5 us at the TC397 CPU clock; it is
 * deliberately generous. Replace with an STM timer wait later if wanted. */
#define ADC_ANALOG_WAKEUP_LOOPS             20000UL

#endif /* ADC_CFG_H */
