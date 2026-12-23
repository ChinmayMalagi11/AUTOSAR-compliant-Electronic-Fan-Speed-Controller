
/*******************************************************************************
 * File:        Adc_Arch.c
 * Module:      ADC Hardware Abstraction
 * Description: TC397 EVADC register-level implementation.
 *              Every register access of the ADC driver is in this file.
 * MCU:         Infineon AURIX TC397
 * Compiler:    TASKING TriCore (target), GCC (host simulation only)
 *
 * Register addresses/bits: Adc_Reg.h (with manual page references).
 * Init order follows [P2] 32.15.4 "Basic Initialization Sequence"
 * (TC3xx User Manual Part 2, PDF p.1261) and [P2] 31.3.3 for CONVCTRL.
 *
 * Written from scratch for the SDP - no iLLD, no copied driver code.
 ******************************************************************************/

#include "Adc_Arch.h"
#include "Adc_Reg.h"
#include "Adc_Internal.h"
#include "Adc_Cfg.h"


/*==============================================================================
 * LOCAL HELPERS
 *============================================================================*/

/* Simple bounded busy-wait. Used only during Adc_Init(). */
static void Adc_Arch_Delay(uint32 Loops)
{
    volatile uint32 i;
    for (i = 0U; i < Loops; i++)
    {
        /* do nothing - 'volatile' stops the compiler removing the loop */
    }
}

/*
 * Wait until (register & Mask) == Expected, or give up after
 * ADC_HW_TIMEOUT_LOOPS reads. Returns E_OK if the condition was met.
 * A timeout means the hardware did not respond -> Adc_Init fails cleanly
 * instead of hanging forever.
 */
static Std_ReturnType Adc_Arch_WaitBits(uint32 Address, uint32 Mask, uint32 Expected)
{
    uint32 loops = 0U;

    while ((ADC_REG32(Address) & Mask) != Expected)
    {
        loops++;
        if (loops >= ADC_HW_TIMEOUT_LOOPS)
        {
            return E_NOT_OK;
        }
    }
    return E_OK;
}


/*==============================================================================
 * ENDINIT UNLOCK / LOCK via SCU_EICON0
 *
 * WHY: EVADC_CLC, CONVCTRL_CLC and CONVCTRL_CCCTRL are "E" (system ENDINIT)
 * protected ([P2] Table 269 / Table 243 access column "SV,E,P"). A write while
 * ENDINIT = 1 is silently discarded ([P1] 9.4.4, PDF p.676), so the module
 * would simply never be switched on.
 *
 * HOW ([P1] EICON0, PDF p.697):
 *  - Password Access: write REL (current value) + EPW (real password) with
 *    ENDINIT bit = 0  -> hardware clears ENDINIT.
 *  - Reading EPW returns bits [7:2] INVERTED, so XOR them back to get the
 *    real password.
 *  - Modify Access: same pattern with ENDINIT bit = 1 -> protection back on.
 *  - Read ENDINIT back before touching protected registers ([P1] note p.677).
 *  - The window is time-limited (ENDINIT timeout counter), so only the few
 *    protected writes are done inside it.
 *============================================================================*/

static Std_ReturnType Adc_Arch_ClearEndinit(void)
{
    uint32 eicon0   = ADC_REG32(SCU_EICON0_ADDR);
    uint32 password = (eicon0 ^ SCU_EICON0_EPW_INV_MSK) & SCU_EICON0_EPW_MSK;
    uint32 reload   = eicon0 & SCU_EICON0_REL_MSK;

    /* Password Access: ENDINIT bit written as 0 */
    ADC_REG32(SCU_EICON0_ADDR) = reload | password;

    return Adc_Arch_WaitBits(SCU_EICON0_ADDR, SCU_EICON0_ENDINIT_MSK, 0U);
}

static Std_ReturnType Adc_Arch_SetEndinit(void)
{
    uint32 eicon0   = ADC_REG32(SCU_EICON0_ADDR);
    uint32 password = (eicon0 ^ SCU_EICON0_EPW_INV_MSK) & SCU_EICON0_EPW_MSK;
    uint32 reload   = eicon0 & SCU_EICON0_REL_MSK;

    /* Modify Access: ENDINIT bit written as 1, same password kept */
    ADC_REG32(SCU_EICON0_ADDR) = reload | password | SCU_EICON0_ENDINIT_MSK;

    return Adc_Arch_WaitBits(SCU_EICON0_ADDR, SCU_EICON0_ENDINIT_MSK,
                             SCU_EICON0_ENDINIT_MSK);
}


/*==============================================================================
 * Adc_Arch_InitModule
 *
 * Steps 1-2 of [P2] 32.15.4:
 *   1. Enable and configure the phase synchronizer (CONVCTRL, [P2] 31.3.3)
 *   2. Enable the EVADC module (EVADC_CLC = 0)
 *
 * Design note (SWS_Adc_00248): CONVCTRL is shared by EVADC and EDSADC, so in
 * a full AUTOSAR stack the MCU driver would own it. This project has no MCU
 * driver, so the ADC driver does it here. Mention this in your design review.
 *============================================================================*/

Std_ReturnType Adc_Arch_InitModule(void)
{
    Std_ReturnType ret;

    /* --- open the ENDINIT window ------------------------------------------ */
    if (Adc_Arch_ClearEndinit() != E_OK)
    {
        return E_NOT_OK;
    }

    /* CONVCTRL: enable module clock (DISR = 0) */
    ADC_REG32(CONVCTRL_CLC_ADDR) = 0x00000000UL;

    /* Writing other module registers while the clock is off causes a bus
     * error ([P2] CLC note, PDF p.1128), so wait for DISS = 0 first. */
    ret = Adc_Arch_WaitBits(CONVCTRL_CLC_ADDR, EVADC_CLC_DISS, 0U);

    if (ret == E_OK)
    {
        /* Unlock CONVCTRL registers (TC = BH), program PHSDIV, lock again.
         * PDWC must be 1 in the same write or PHSDIV is not changed. */
        ADC_REG32(CONVCTRL_CCCTRL_ADDR) = CONVCTRL_CCCTRL_UNLOCK;
        ADC_REG32(CONVCTRL_PHSCFG_ADDR) = CONVCTRL_PHSCFG_PDWC |
                                          ((uint32)ADC_PHSDIV & CONVCTRL_PHSCFG_PHSDIV_MSK);
        ADC_REG32(CONVCTRL_CCCTRL_ADDR) = CONVCTRL_CCCTRL_LOCK;

        /* EVADC: enable module clock (DISR = 0) - manual: EVADC_CLC = 0 */
        ADC_REG32(EVADC_CLC_ADDR) = 0x00000000UL;
    }

    /* --- close the ENDINIT window (always, even after an error) ----------- */
    if (Adc_Arch_SetEndinit() != E_OK)
    {
        ret = E_NOT_OK;
    }

    if (ret != E_OK)
    {
        return E_NOT_OK;
    }

    /* EVADC registers may only be accessed once the clock really runs */
    return Adc_Arch_WaitBits(EVADC_CLC_ADDR, EVADC_CLC_DISS, 0U);
}


/*==============================================================================
 * Adc_Arch_InitHwUnit
 *
 * [P2] 32.15.4 "Enable a primary/secondary group" for one EVADC group x,
 * plus the interrupt path needed for the conversion-complete event.
 *============================================================================*/

Std_ReturnType Adc_Arch_InitHwUnit(const Adc_HwUnitConfigType* HwUnitCfgPtr)
{
    uint8  x;
    uint32 sevnp;

    if (HwUnitCfgPtr == NULL_PTR)
    {
        return E_NOT_OK;
    }

    x = HwUnitCfgPtr->HwGroupId;

    /* This milestone binds exactly one ISR (G0 SR0). Any other EVADC group
     * would convert but never signal completion, so reject it here. */
    if (x != 0U)
    {
        return E_NOT_OK;
    }

    /* 1. Analog clock: fADCI = fADC / (DIVA+1)  ([P2] GxANCFG p.1144).
     *    All other bits 0, as in the manual example (0x00300000). */
    ADC_REG32(EVADC_GxANCFG_ADDR(x)) =
        ((uint32)HwUnitCfgPtr->AnalogClockDiv << EVADC_GxANCFG_DIVA_POS) & EVADC_GxANCFG_DIVA_MSK;

    /* 2. Switch the analog converter on: ANONC = 11B normal operation */
    ADC_REG32(EVADC_GxARBCFG_ADDR(x)) = EVADC_GxARBCFG_ANONC_NORMAL;

    /* 3. Wait >= 5 us for the analog part to wake up ([P2] 32.15.4) */
    Adc_Arch_Delay(ADC_ANALOG_WAKEUP_LOOPS);

    /* 4. Enable arbitration slot 0 (queue source 0), priority 0,
     *    wait-for-start mode. Manual: GxARBPR = 0x01000000 */
    ADC_REG32(EVADC_GxARBPR_ADDR(x)) = EVADC_GxARBPR_ASEN0;

    /* 5. Queue 0: flush leftovers, clear event, then ENGT = 01B so every
     *    valid queue entry is converted at once (software trigger). */
    ADC_REG32(EVADC_GxQMR0_ADDR(x)) = EVADC_GxQMR_FLUSH | EVADC_GxQMR_CEV | EVADC_GxQMR_ENGT_ALWAYS;

    /* 6. Input class 0: sample time (STCS), standard 12-bit conversion (CMS=0) */
    ADC_REG32(EVADC_GxICLASS_ADDR(x, 0U)) =
        (uint32)HwUnitCfgPtr->SampleTimeStcs & EVADC_GxICLASS_STCS_MSK;

    /* 7. Interrupt path, part 1 (inside EVADC):
     *    source event 0 (queue 0 finished an entry with ENSI=1)
     *    -> service request line 0 of group x (SEV0NP = 0H). */
    ADC_REG32(EVADC_GxSEFCLR_ADDR(x)) = EVADC_GxSEFCLR_SEV0;     /* clear stale flag */
    sevnp  = ADC_REG32(EVADC_GxSEVNP_ADDR(x));
    sevnp &= ~EVADC_GxSEVNP_SEV0NP_MSK;                          /* SEV0NP = 0 -> SR0 */
    ADC_REG32(EVADC_GxSEVNP_ADDR(x)) = sevnp;

    /* 8. Interrupt path, part 2 (Interrupt Router, [P1] 16.4.1):
     *    SRC for GxSR0: priority = ADC_ISR_PRIORITY_G0, TOS = CPU0, enabled.
     *    CLRR/IOVCLR/SWSCLR clear any old pending state in the same write. */
    ADC_REG32(SRC_VADC_ADDR(x, 0U)) =
        ((uint32)ADC_ISR_PRIORITY_G0 & SRC_SRPN_MSK) |
        ((SRC_TOS_CPU0 << SRC_TOS_POS) & SRC_TOS_MSK) |
        SRC_SRE | SRC_CLRR | SRC_IOVCLR | SRC_SWSCLR;

    return E_OK;
}


/*==============================================================================
 * Adc_Arch_ConfigGroupChannels
 *
 * GxCHCTRy for each channel: which input class (sample time) and which
 * result register GxRESy receives the value ([P2] p.1174-1175).
 * GxRCRy is written to 0: overwrite mode, no FIFO, no result interrupt
 * (completion is signalled by the source event instead).
 *============================================================================*/

Std_ReturnType Adc_Arch_ConfigGroupChannels(const Adc_GroupConfigType* GroupCfgPtr)
{
    uint8 i;

    if ((GroupCfgPtr == NULL_PTR) || (GroupCfgPtr->ChannelConfigPtr == NULL_PTR))
    {
        return E_NOT_OK;
    }

    for (i = 0U; i < GroupCfgPtr->NumChannels; i++)
    {
        const Adc_ChannelConfigType* ch = &GroupCfgPtr->ChannelConfigPtr[i];
        uint32 chctr;

        /* Range checks against the hardware (primary group: 8 channels,
         * 16 result registers, 2 group input classes) */
        if ((ch->HwGroupId > 7U) || (ch->HwChannelId > 7U) ||
            (ch->ResultRegister > 15U) || (ch->InputClass > 1U))
        {
            return E_NOT_OK;
        }

        chctr  = (uint32)ch->InputClass & EVADC_GxCHCTR_ICLSEL_MSK;
        chctr |= ((uint32)ch->ResultRegister << EVADC_GxCHCTR_RESREG_POS) & EVADC_GxCHCTR_RESREG_MSK;
        /* RESTGT = 0: group result register, not GLOBRES */
#if (ADC_RESULT_ALIGN_LEFT == STD_ON)
        chctr |= EVADC_GxCHCTR_RESPOS;     /* left-aligned 12-bit result */
#endif
        ADC_REG32(EVADC_GxCHCTR_ADDR(ch->HwGroupId, ch->HwChannelId)) = chctr;

        ADC_REG32(EVADC_GxRCR_ADDR(ch->HwGroupId, ch->ResultRegister)) = 0x00000000UL;
    }

    return E_OK;
}


/*==============================================================================
 * Adc_Arch_Calibrate
 *
 * [P2] 32.15.2: start-up calibration once after reset, triggered by
 * GLOBCFG.SUCAL = 1 after the analog blocks are on; completion when
 * GxARBCFG.CAL = 0. Conversions must not start before that.
 *============================================================================*/

Std_ReturnType Adc_Arch_Calibrate(const Adc_HwUnitConfigType* HwUnitCfgPtr,
                                  uint8 NumHwUnits)
{
    uint8 u;

    ADC_REG32(EVADC_GLOBCFG_ADDR) = EVADC_GLOBCFG_SUCAL;

    /* Dummy read: makes sure the SUCAL write has reached the module before
     * we start polling CAL (CAL is set 1 clock after SUCAL). */
    (void)ADC_REG32(EVADC_GLOBCFG_ADDR);

    for (u = 0U; u < NumHwUnits; u++)
    {
        if (Adc_Arch_WaitBits(EVADC_GxARBCFG_ADDR(HwUnitCfgPtr[u].HwGroupId),
                              EVADC_GxARBCFG_CAL, 0U) != E_OK)
        {
            return E_NOT_OK;
        }
    }
    return E_OK;
}


/*==============================================================================
 * Adc_Arch_StartGroupConversion
 *
 * Queue source 0 holds a list of channel numbers. Each write to GxQINR0
 * appends one entry ([P2] p.1159). With ENGT = 01B they are converted
 * immediately, one after another (= the "group").
 *   RF   = 0 : each entry converted once (one-shot)
 *   EXTR = 0 : no hardware trigger (software trigger source)
 *   ENSI = 1 : only on the LAST entry -> one source event when the whole
 *              group is done -> one interrupt per group conversion.
 *============================================================================*/

Std_ReturnType Adc_Arch_StartGroupConversion(const Adc_GroupConfigType* GroupCfgPtr)
{
    uint8 i;
    uint8 x;
    uint8 last;

    if ((GroupCfgPtr == NULL_PTR) || (GroupCfgPtr->NumChannels == 0U))
    {
        return E_NOT_OK;
    }

    x    = GroupCfgPtr->ChannelConfigPtr[0].HwGroupId;
    last = (uint8)(GroupCfgPtr->NumChannels - 1U);

    /* Queue must be empty - otherwise an older request is still pending */
    if ((ADC_REG32(EVADC_GxQSR0_ADDR(x)) & EVADC_GxQSR_EMPTY) == 0U)
    {
        return E_NOT_OK;
    }

    /* Clear an old source event so the coming interrupt is the new one */
    ADC_REG32(EVADC_GxSEFCLR_ADDR(x)) = EVADC_GxSEFCLR_SEV0;

    for (i = 0U; i <= last; i++)
    {
        uint32 qinr = (uint32)GroupCfgPtr->ChannelConfigPtr[i].HwChannelId & EVADC_GxQINR_REQCHNR_MSK;

        if (i == last)
        {
            qinr |= EVADC_GxQINR_ENSI;
        }
        ADC_REG32(EVADC_GxQINR0_ADDR(x)) = qinr;
    }

    return E_OK;
}


/*==============================================================================
 * Adc_Arch_ReadGroupResults
 *
 * Reading GxRESy also clears its valid flag VF ([P2] p.1209).
 * RESULT is 16 bits wide; a standard conversion fills bits 11:0
 * (right-aligned) or 15:4 (RESPOS=1, left-aligned). Other bits are masked
 * off (SWS_Adc_00122).
 *============================================================================*/

void Adc_Arch_ReadGroupResults(const Adc_GroupConfigType* GroupCfgPtr,
                               Adc_ValueGroupType* BufferPtr)
{
    uint8 i;

    for (i = 0U; i < GroupCfgPtr->NumChannels; i++)
    {
        const Adc_ChannelConfigType* ch = &GroupCfgPtr->ChannelConfigPtr[i];
        uint32 res = ADC_REG32(EVADC_GxRES_ADDR(ch->HwGroupId, ch->ResultRegister));

#if (ADC_RESULT_ALIGN_LEFT == STD_ON)
        BufferPtr[i] = (Adc_ValueGroupType)(res & 0x0000FFF0UL);
#else
        BufferPtr[i] = (Adc_ValueGroupType)(res & 0x00000FFFUL);
#endif
    }
}


/*==============================================================================
 * CRITICAL SECTION
 * Simple global interrupt disable/enable (TASKING intrinsics __disable /
 * __enable, see [P1] 16.11 note). Assumes the caller runs with interrupts
 * enabled (normal task context). In a full stack this would be
 * SchM_Enter_Adc_xxx() from the BSW scheduler.
 *============================================================================*/

void Adc_Arch_EnterCritical(void)
{
#if defined(__TASKING__)
    __disable();
#endif
}

void Adc_Arch_ExitCritical(void)
{
#if defined(__TASKING__)
    __enable();
#endif
}


/*==============================================================================
 * INTERRUPT SERVICE ROUTINE - EVADC Group 0, service request line 0
 *
 * SWS_Adc_00078: the ISR clears the interrupt flag and triggers the
 * notification. Flag clearing is done here; everything AUTOSAR-related
 * (copy to buffer, status, callback) is done in Adc.c.
 *
 * TASKING syntax: __interrupt(n) puts the ISR at vector/priority n,
 * __vector_table(0) = CPU0's table. n MUST equal the SRPN written into the
 * SRC register in Adc_Arch_InitHwUnit() - both use ADC_ISR_PRIORITY_G0.
 * Interrupts must be enabled globally by the application (__enable()).
 *============================================================================*/

static void Adc_Arch_IsrHandler(uint8 HwGroupId)
{
    /* clear the source event flag (write-1-to-clear register) */
    ADC_REG32(EVADC_GxSEFCLR_ADDR(HwGroupId)) = EVADC_GxSEFCLR_SEV0;

    Adc_Internal_ConversionCompleteHandler(HwGroupId);
}

#if defined(__TASKING__)
void __interrupt(ADC_ISR_PRIORITY_G0) __vector_table(0) Adc_Isr_EvadcG0Sr0(void)
#else
void Adc_Isr_EvadcG0Sr0(void);
void Adc_Isr_EvadcG0Sr0(void)
#endif
{
    Adc_Arch_IsrHandler(0U);
}


/*==============================================================================
 * HOST SIMULATION (PC only) - fake register memory
 *
 * Lets the test team run Adc.c/Adc_Arch.c on a PC (MSYS2/GCC):
 *   gcc -DADC_HOST_SIMULATION ...
 * It does NOT prove anything about the real hardware - it only checks the
 * driver logic and which registers get written with which values.
 *============================================================================*/

#if defined(ADC_HOST_SIMULATION)

#define ADC_SIM_MAX_REGS  128U

static uint32 Adc_Sim_Addr[ADC_SIM_MAX_REGS];
static volatile uint32 Adc_Sim_Val[ADC_SIM_MAX_REGS];
static uint32 Adc_Sim_Used = 0U;
static volatile uint32 Adc_Sim_Dummy;

volatile uint32* Adc_Sim_RegPtr(uint32 Address)
{
    uint32 i;
    for (i = 0U; i < Adc_Sim_Used; i++)
    {
        if (Adc_Sim_Addr[i] == Address)
        {
            return &Adc_Sim_Val[i];
        }
    }
    if (Adc_Sim_Used < ADC_SIM_MAX_REGS)
    {
        Adc_Sim_Addr[Adc_Sim_Used] = Address;
        Adc_Sim_Val[Adc_Sim_Used]  = 0U;
        Adc_Sim_Used++;
        return &Adc_Sim_Val[Adc_Sim_Used - 1U];
    }
    return &Adc_Sim_Dummy;
}

uint32 Adc_Sim_ReadReg(uint32 Address)
{
    return *Adc_Sim_RegPtr(Address);
}

void Adc_Sim_Reset(void)
{
    Adc_Sim_Used = 0U;
    /* reset values from the manuals */
    *Adc_Sim_RegPtr(SCU_EICON0_ADDR)      = 0xFFFC000EUL;   /* [P1] p.697  */
    *Adc_Sim_RegPtr(EVADC_CLC_ADDR)       = 0x00000003UL;   /* [P2] p.1128 */
    *Adc_Sim_RegPtr(EVADC_GxQSR0_ADDR(0)) = 0x00000020UL;   /* EMPTY = 1   */
}

/* Pretend the hardware finished: write a result, raise the interrupt */
void Adc_Sim_CompleteConversion(uint8 HwGroupId, uint8 ResultReg, uint16 RawValue)
{
    uint32 res = EVADC_GxRES_VF | (uint32)RawValue;
    *Adc_Sim_RegPtr(EVADC_GxRES_ADDR(HwGroupId, ResultReg)) = res;
    *Adc_Sim_RegPtr(EVADC_GxSEFLAG_ADDR(HwGroupId)) |= EVADC_GxSEFLAG_SEV0;
    Adc_Arch_IsrHandler(HwGroupId);
}

#endif /* ADC_HOST_SIMULATION */

/*******************************************************************************
 * End of File
 ******************************************************************************/
