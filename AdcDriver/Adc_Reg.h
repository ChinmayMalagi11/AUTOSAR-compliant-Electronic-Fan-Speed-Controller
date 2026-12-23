/*******************************************************************************
 * File:        Adc_Reg.h
 * Module:      ADC MCAL Driver - TC397 register map
 * Description: Addresses and bit fields of every hardware register used by
 *              the ADC driver. Nothing else in the driver may contain a raw
 *              address or bit position - they all come from this file.
 * MCU:         Infineon AURIX TC397
 *
 * SOURCES (page numbers = PDF page in the files used by the team):
 *   [P2] AURIX TC3xx User Manual Part 2, V2.0.0 (2021-02)
 *   [P1] AURIX TC3xx User Manual Part 1, V2.0.0 (2021-02)
 *
 * Every value below was read from those manuals EXCEPT the one entry marked
 * "UNVERIFIED" - see the comment there before running on hardware.
 ******************************************************************************/

#ifndef ADC_REG_H
#define ADC_REG_H

#include "Std_Types.h"

/*==============================================================================
 * REGISTER ACCESS MACRO
 *
 * All registers are 32-bit and must be accessed as volatile so that the
 * compiler never caches or removes a read/write.
 *
 * ADC_HOST_SIMULATION: when building on the PC (MSYS2/GCC) there is no EVADC
 * at these addresses. In that mode the same code accesses a fake memory array
 * inside Adc_Arch.c instead, so the driver logic can be unit-tested on the PC.
 * On the TC397 (TASKING) this switch is NOT defined and the real addresses
 * are used.
 *============================================================================*/
#if defined(ADC_HOST_SIMULATION)
extern volatile uint32* Adc_Sim_RegPtr(uint32 Address);
#define ADC_REG32(addr)        (*Adc_Sim_RegPtr((uint32)(addr)))
#else
#define ADC_REG32(addr)        (*(volatile uint32*)(addr))
#endif


/*==============================================================================
 * MODULE BASE ADDRESSES
 * [P1] Ch. 2 Memory Map, Segment 15 table (PDF p.91 ff.)
 *   F002 0000H - F002 3FFFH  EVADC
 *   F002 5000H - F002 50FFH  CONVCTRL
 *   F003 6000H - F003 63FFH  SCU
 *   F003 8000H - F003 9FFFH  Interrupt Router SRC registers
 *============================================================================*/
#define EVADC_BASE                 0xF0020000UL
#define CONVCTRL_BASE              0xF0025000UL
#define SCU_BASE                   0xF0036000UL
#define SRC_BASE                   0xF0038000UL


/*==============================================================================
 * SCU - ENDINIT GLOBAL CONTROL (used to unlock "E" protected registers)
 * [P1] 9.4.4 (PDF p.676-677): registers marked "E" can only be written while
 *      a CPU WDT ENDINIT = 0 OR EICON0.ENDINIT = 0. The manual recommends
 *      EICON0 for "E" registers so the CPU watchdog is not affected.
 * [P1] EICON0 register (PDF p.697): offset 029CH
 *      bit 1     ENDINIT  (clear during Password Access, set during Modify)
 *      bit 15:2  EPW      password; a READ returns bits [7:2] inverted
 *      bit 31:16 REL      must be written with its current contents
 *============================================================================*/
#define SCU_EICON0_ADDR            (SCU_BASE + 0x029CUL)
#define SCU_EICON0_ENDINIT_MSK     (1UL << 1)
#define SCU_EICON0_EPW_MSK         0x0000FFFCUL      /* bits 15:2         */
#define SCU_EICON0_EPW_INV_MSK     0x000000FCUL      /* bits 7:2 inverted */
#define SCU_EICON0_REL_MSK         0xFFFF0000UL      /* bits 31:16        */


/*==============================================================================
 * CONVCTRL - PHASE SYNCHRONIZER  [P2] Ch. 31 (PDF p.1096-1116)
 * Must be configured before EVADC conversions ([P2] 32.15.4, PDF p.1261).
 *
 *   CLC     offset 000H  SV,E,P   (ENDINIT protected)
 *   CCCTRL  offset 07CH  SV,E,P   TC[31:28] = BH unlocks the module registers
 *   PHSCFG  offset 080H  SV,P,M   PHSDIV[3:0], PDWC bit 15 (write enable)
 *============================================================================*/
#define CONVCTRL_CLC_ADDR          (CONVCTRL_BASE + 0x000UL)
#define CONVCTRL_CCCTRL_ADDR       (CONVCTRL_BASE + 0x07CUL)
#define CONVCTRL_PHSCFG_ADDR       (CONVCTRL_BASE + 0x080UL)

#define CONVCTRL_CCCTRL_UNLOCK     0xB0000000UL      /* TC = 1011B        */
#define CONVCTRL_CCCTRL_LOCK       0x00000000UL
#define CONVCTRL_PHSCFG_PDWC       (1UL << 15)
#define CONVCTRL_PHSCFG_PHSDIV_MSK 0x0000000FUL


/*==============================================================================
 * EVADC GLOBAL REGISTERS  [P2] 32.17 Table 269 (PDF p.1267)
 *============================================================================*/
#define EVADC_CLC_ADDR             (EVADC_BASE + 0x0000UL)   /* SV,E,P     */
#define EVADC_GLOBCFG_ADDR         (EVADC_BASE + 0x0080UL)

/* CLC  [P2] PDF p.1128 */
#define EVADC_CLC_DISR             (1UL << 0)   /* write 0 = enable clock   */
#define EVADC_CLC_DISS             (1UL << 1)   /* 0 = module clock running */

/* GLOBCFG  [P2] PDF p.1135 */
#define EVADC_GLOBCFG_SUCAL        (1UL << 31)  /* start-up calibration     */


/*==============================================================================
 * EVADC GROUP x REGISTERS  (x = 0..11, group stride 400H)
 * [P2] 32.17 Table 269 (PDF p.1268-1270)
 *============================================================================*/
#define EVADC_GRP_STRIDE                   0x400UL
#define EVADC_GRP_ADDR(x, off)  (EVADC_BASE + (off) + ((uint32)(x) * EVADC_GRP_STRIDE))

#define EVADC_GxARBCFG_ADDR(x)             EVADC_GRP_ADDR((x), 0x0480UL)
#define EVADC_GxARBPR_ADDR(x)              EVADC_GRP_ADDR((x), 0x0484UL)
#define EVADC_GxANCFG_ADDR(x)              EVADC_GRP_ADDR((x), 0x0488UL)
#define EVADC_GxICLASS_ADDR(x, i)          (EVADC_GRP_ADDR((x), 0x04A0UL) + ((uint32)(i) * 4UL))
#define EVADC_GxQMR0_ADDR(x)               EVADC_GRP_ADDR((x), 0x0504UL)
#define EVADC_GxQSR0_ADDR(x)               EVADC_GRP_ADDR((x), 0x0508UL)
#define EVADC_GxQINR0_ADDR(x)              EVADC_GRP_ADDR((x), 0x0510UL)
#define EVADC_GxSEFLAG_ADDR(x)             EVADC_GRP_ADDR((x), 0x0588UL)
#define EVADC_GxSEFCLR_ADDR(x)             EVADC_GRP_ADDR((x), 0x0598UL)
#define EVADC_GxSEVNP_ADDR(x)              EVADC_GRP_ADDR((x), 0x05C0UL)
#define EVADC_GxCHCTR_ADDR(x, y)           (EVADC_GRP_ADDR((x), 0x0600UL) + ((uint32)(y) * 4UL))
#define EVADC_GxRCR_ADDR(x, y)             (EVADC_GRP_ADDR((x), 0x0680UL) + ((uint32)(y) * 4UL))
#define EVADC_GxRES_ADDR(x, y)             (EVADC_GRP_ADDR((x), 0x0700UL) + ((uint32)(y) * 4UL))

/* GxANCFG  [P2] PDF p.1143-1144 (reset value 0030 0004H) */
#define EVADC_GxANCFG_DIVA_POS             20U       /* bits 24:20          */
#define EVADC_GxANCFG_DIVA_MSK             (0x1FUL << 20)

/* GxARBCFG  [P2] PDF p.1168-1169 */
#define EVADC_GxARBCFG_ANONC_MSK           0x3UL     /* bits 1:0            */
#define EVADC_GxARBCFG_ANONC_NORMAL        0x3UL     /* 11B normal operation*/
#define EVADC_GxARBCFG_ANONC_OFF           0x0UL
#define EVADC_GxARBCFG_CAL                 (1UL << 28) /* 1 = calibrating  */
#define EVADC_GxARBCFG_BUSY                (1UL << 30)

/* GxARBPR  [P2] PDF p.1170 */
#define EVADC_GxARBPR_PRIO0_MSK            0x3UL     /* bits 1:0            */
#define EVADC_GxARBPR_ASEN0                (1UL << 24) /* enable source 0   */

/* GxQMR0  [P2] PDF p.1156-1157 */
#define EVADC_GxQMR_ENGT_ALWAYS            0x1UL     /* 01B: issue requests */
#define EVADC_GxQMR_ENGT_MSK               0x3UL
#define EVADC_GxQMR_FLUSH                  (1UL << 10)
#define EVADC_GxQMR_CEV                    (1UL << 11)

/* GxQSR0  [P2] PDF p.1157-1158 (reset value 0000 0020H) */
#define EVADC_GxQSR_EMPTY                  (1UL << 5)

/* GxQINR0  [P2] PDF p.1159 */
#define EVADC_GxQINR_REQCHNR_MSK           0x1FUL    /* bits 4:0            */
#define EVADC_GxQINR_RF                    (1UL << 5) /* refill (not used)  */
#define EVADC_GxQINR_ENSI                  (1UL << 6) /* source interrupt   */
#define EVADC_GxQINR_EXTR                  (1UL << 7) /* wait for HW trigger*/

/* GxICLASSi  [P2] PDF p.1176-1177, sample time coding Table 255 */
#define EVADC_GxICLASS_STCS_MSK            0x1FUL    /* bits 4:0            */
#define EVADC_GxICLASS_CMS_POS             8U        /* bits 9:8            */

/* GxCHCTRy  [P2] PDF p.1174-1175 */
#define EVADC_GxCHCTR_ICLSEL_MSK           0x3UL     /* bits 1:0            */
#define EVADC_GxCHCTR_RESREG_POS           16U       /* bits 19:16          */
#define EVADC_GxCHCTR_RESREG_MSK           (0xFUL << 16)
#define EVADC_GxCHCTR_RESTGT               (1UL << 20) /* 1 = global result */
#define EVADC_GxCHCTR_RESPOS               (1UL << 21) /* 1 = left aligned  */

/* GxRESy  [P2] PDF p.1208-1209 */
#define EVADC_GxRES_RESULT_MSK             0x0000FFFFUL
#define EVADC_GxRES_VF                     (1UL << 31) /* cleared on read   */

/* GxSEFLAG / GxSEFCLR / GxSEVNP  [P2] PDF p.1247-1248 */
#define EVADC_GxSEFLAG_SEV0                (1UL << 0)
#define EVADC_GxSEFCLR_SEV0                (1UL << 0)
#define EVADC_GxSEVNP_SEV0NP_MSK           0xFUL     /* bits 3:0            */


/*==============================================================================
 * INTERRUPT ROUTER - SERVICE REQUEST CONTROL REGISTER (SRC)
 * [P1] 16.4.1, SRC register format (PDF p.1367-1369)
 *   SRPN 7:0, SRE bit 10, TOS 13:11, SRR 24, CLRR 25, IOVCLR 28, SWSCLR 30
 * [P1] TOS coding: 000B = CPU0
 * [P1] Table 555 (PDF p.1392): SRC registers at F003 8000H
 *============================================================================*/
#define SRC_SRPN_MSK               0x000000FFUL
#define SRC_SRE                    (1UL << 10)
#define SRC_TOS_POS                11U
#define SRC_TOS_MSK                (0x7UL << 11)
#define SRC_TOS_CPU0               0x0UL
#define SRC_SRR                    (1UL << 24)
#define SRC_CLRR                   (1UL << 25)
#define SRC_IOVCLR                 (1UL << 28)
#define SRC_SWSCLR                 (1UL << 30)

/*
 * >>> UNVERIFIED <<<  Address offset of SRC_VADCG0SR0 (service request
 * line 0 of EVADC group 0).
 *
 * The per-module SRC offset table is NOT in Part 1 or Part 2; [P1] 16.5.1
 * says it is in the device-specific documentation (TC39x Appendix).
 * Value below = 0x980 (from general TC3xx knowledge, NOT from your manuals).
 *
 * VERIFY BEFORE FLASHING: in your ADS project open
 *   Libraries/Infra/Sfr/TC39B/_Reg/IfxSrc_reg.h
 * and search for "SRC_VADCG0SR0". It shows the address directly.
 * Reading a register-definition header is allowed under the "from scratch"
 * rule - it is documentation, not a driver.
 * Group x, line n: assumed  0x980 + x*0x10 + n*4  (verify the same way).
 */
/* VERIFIED against iLLD TC39B IfxSrc_reg.h: SRC_VADC_G0_SR0 = 0xF0038670,
 * G0_SR1 = 0xF0038674, G1_SR0 = 0xF0038680 (so 0x670 + x*0x10 + n*4).
 * The earlier guess 0x980 was wrong. */
#define SRC_VADCG0SR0_OFFSET       0x0670UL
#define SRC_VADC_ADDR(x, n)        (SRC_BASE + SRC_VADCG0SR0_OFFSET + ((uint32)(x) * 0x10UL) + ((uint32)(n) * 4UL))

#endif /* ADC_REG_H */
