
/*******************************************************************************
 * File:        Adc_Arch.h
 * Module:      ADC Hardware Abstraction
 * Description: Interface between the AUTOSAR layer (Adc.c) and the
 *              TC397 EVADC register-level layer (Adc_Arch.c).
 * MCU:         Infineon AURIX TC397
 *
 * RULE: functions here take hardware-level parameters (EVADC group number,
 * configuration pointers) and know nothing about AUTOSAR group states.
 ******************************************************************************/

#ifndef ADC_ARCH_H
#define ADC_ARCH_H

#include "Std_Types.h"
#include "Adc_Types.h"
#include "Adc_PBcfg.h"

/*==============================================================================
 * INITIALIZATION  (used by Adc_Init)
 *============================================================================*/

/* Phase synchronizer + EVADC module clock. Called once. */
Std_ReturnType Adc_Arch_InitModule(void);

/* Analog part, arbiter, queue 0, input class, interrupt routing of one
 * EVADC group. Does NOT start calibration. */
Std_ReturnType Adc_Arch_InitHwUnit(const Adc_HwUnitConfigType* HwUnitCfgPtr);

/* Writes GxCHCTRy for every channel of one AUTOSAR group. */
Std_ReturnType Adc_Arch_ConfigGroupChannels(const Adc_GroupConfigType* GroupCfgPtr);

/* Starts start-up calibration of all enabled converters and waits until the
 * given EVADC groups report CAL = 0. */
Std_ReturnType Adc_Arch_Calibrate(const Adc_HwUnitConfigType* HwUnitCfgPtr,
                                  uint8 NumHwUnits);


/*==============================================================================
 * CONVERSION  (used by Adc_StartGroupConversion)
 *============================================================================*/

/* Loads all channels of the group into EVADC queue 0; the hardware starts
 * immediately. The last entry raises a source event -> interrupt. */
Std_ReturnType Adc_Arch_StartGroupConversion(const Adc_GroupConfigType* GroupCfgPtr);


/*==============================================================================
 * RESULTS  (used by the completion handler in Adc.c)
 *============================================================================*/

/* Copies the latest result of every group channel from GxRESy into the
 * buffer, in group channel order (SWS_Adc_00318), aligned per
 * ADC_RESULT_ALIGNMENT, other bits masked (SWS_Adc_00122). */
void Adc_Arch_ReadGroupResults(const Adc_GroupConfigType* GroupCfgPtr,
                               Adc_ValueGroupType* BufferPtr);


/*==============================================================================
 * CRITICAL SECTION (protects runtime data shared with the ISR)
 *============================================================================*/

void Adc_Arch_EnterCritical(void);
void Adc_Arch_ExitCritical(void);


/*==============================================================================
 * HOST SIMULATION HOOKS (PC build only, never on the TC397)
 *============================================================================*/

#if defined(ADC_HOST_SIMULATION)
void Adc_Sim_Reset(void);
void Adc_Sim_CompleteConversion(uint8 HwGroupId, uint8 ResultReg, uint16 RawValue);
uint32 Adc_Sim_ReadReg(uint32 Address);
#endif

#endif /* ADC_ARCH_H */
