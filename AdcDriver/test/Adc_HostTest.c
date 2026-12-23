/*******************************************************************************
 * File:        Adc_HostTest.c
 * Description: PC (MSYS2/GCC) unit test of the ADC driver logic, using the
 *              fake register memory in Adc_Arch.c (ADC_HOST_SIMULATION).
 *              Proves: AUTOSAR checks/DET codes, state machine, and the
 *              VALUES written to each register. It does NOT prove the
 *              TC397 hardware works - only the board can do that.
 *
 * Build (from the driver folder):
 *   gcc -DADC_HOST_SIMULATION -I. test/Adc_HostTest.c Adc.c Adc_Arch.c \
 *       Adc_PBcfg.c Det.c -o adc_test && ./adc_test
 ******************************************************************************/
#include <stdio.h>
#include "Adc.h"
#include "Adc_Internal.h"
#include "Adc_Arch.h"
#include "Adc_Reg.h"
#include "Det.h"

static int g_pass = 0, g_fail = 0;
static volatile int g_notifCount = 0;

/* The notification callback named in Adc_PBcfg.c */
void IoHwAb_AdcNotification0(void) { g_notifCount++; }

#define CHECK(cond, text) do { if (cond) { g_pass++; printf("  PASS  %s\n", text); } \
                               else { g_fail++; printf("  FAIL  %s\n", text); } } while (0)

static int lastDev(uint8 api, uint8 err)
{
    uint16 m; uint8 a, e;
    return (Det_GetLastError(&m, &a, &e) == E_OK) && (m == ADC_MODULE_ID) && (a == api) && (e == err);
}
static int lastRun(uint8 api, uint8 err)
{
    uint16 m; uint8 a, e;
    return (Det_GetLastRuntimeError(&m, &a, &e) == E_OK) && (m == ADC_MODULE_ID) && (a == api) && (e == err);
}

int main(void)
{
    Adc_ValueGroupType buf[1] = { 0xFFFFU };
    uint16 devBefore;

    Det_Init();
    Adc_Sim_Reset();

    printf("\n[1] Calls before Adc_Init\n");
    CHECK(Adc_SetupResultBuffer(0U, buf) == E_NOT_OK, "SetupResultBuffer returns E_NOT_OK");
    CHECK(lastDev(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_UNINIT), "DET ADC_E_UNINIT (0x0A), API 0x0C");
    Adc_StartGroupConversion(0U);
    CHECK(lastDev(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_UNINIT), "Start: DET ADC_E_UNINIT, API 0x02");
    Adc_EnableGroupNotification(0U);
    CHECK(lastDev(ADC_ENABLE_GROUP_NOTIFICATION_API_ID, ADC_E_UNINIT), "EnableNotif: DET ADC_E_UNINIT, API 0x07");

    printf("\n[2] Adc_Init\n");
    Adc_Init(NULL_PTR);
    CHECK(lastDev(ADC_INIT_API_ID, ADC_E_PARAM_POINTER), "Init(NULL): DET ADC_E_PARAM_POINTER");
    CHECK(Adc_DriverInitialized == FALSE, "driver still uninitialised");

    Adc_Init(&Adc_Config);
    CHECK(Adc_DriverInitialized == TRUE, "Init(&Adc_Config) succeeds");
    CHECK(Adc_GroupRuntime[0].Status == ADC_IDLE, "group 0 is ADC_IDLE (SWS_Adc_00307)");
    CHECK(Adc_GroupRuntime[0].NotificationEnabled == FALSE, "notification disabled (SWS_Adc_00077)");

    printf("\n[3] Register values written by Adc_Init (compare with UM Part 2, 32.15.4)\n");
    CHECK(Adc_Sim_ReadReg(CONVCTRL_CLC_ADDR)      == 0x00000000UL, "CONVCTRL_CLC  = 0x00000000 (module on)");
    CHECK(Adc_Sim_ReadReg(CONVCTRL_PHSCFG_ADDR)   == 0x00008007UL, "CONVCTRL_PHSCFG = 0x00008007 (manual example)");
    CHECK(Adc_Sim_ReadReg(CONVCTRL_CCCTRL_ADDR)   == 0x00000000UL, "CONVCTRL_CCCTRL re-locked");
    CHECK(Adc_Sim_ReadReg(EVADC_CLC_ADDR)         == 0x00000000UL, "EVADC_CLC     = 0x00000000 (manual)");
    CHECK(Adc_Sim_ReadReg(EVADC_GxANCFG_ADDR(0))  == 0x00300000UL, "G0ANCFG       = 0x00300000 (manual)");
    CHECK(Adc_Sim_ReadReg(EVADC_GxARBCFG_ADDR(0)) == 0x00000003UL, "G0ARBCFG      = 0x00000003 (manual)");
    CHECK(Adc_Sim_ReadReg(EVADC_GLOBCFG_ADDR)     == 0x80000000UL, "GLOBCFG       = 0x80000000 (manual)");
    CHECK(Adc_Sim_ReadReg(EVADC_GxARBPR_ADDR(0))  == 0x01000000UL, "G0ARBPR       = 0x01000000 (manual)");
    CHECK((Adc_Sim_ReadReg(EVADC_GxQMR0_ADDR(0)) & 0x3UL) == 0x1UL, "G0QMR0.ENGT   = 01B (manual: 0x00000001)");
    CHECK(Adc_Sim_ReadReg(EVADC_GxICLASS_ADDR(0,0)) == 0x00000011UL, "G0ICLASS0     = 0x11 (STCS, 0.85 us)");
    CHECK(Adc_Sim_ReadReg(EVADC_GxCHCTR_ADDR(0,0)) == 0x00000000UL, "G0CHCTR0      = 0 (class 0, G0RES0, right)");
    CHECK(Adc_Sim_ReadReg(SRC_VADC_ADDR(0,0)) == (10UL | SRC_SRE | SRC_CLRR | SRC_IOVCLR | SRC_SWSCLR),
          "SRC_VADCG0SR0 = SRPN 10, TOS CPU0, SRE=1");
    CHECK((Adc_Sim_ReadReg(SCU_EICON0_ADDR) & SCU_EICON0_ENDINIT_MSK) != 0U, "ENDINIT protection back ON");

    printf("\n[4] Second Adc_Init\n");
    Adc_Init(&Adc_Config);
    CHECK(lastDev(ADC_INIT_API_ID, ADC_E_ALREADY_INITIALIZED), "DET ADC_E_ALREADY_INITIALIZED (0x0D)");

    printf("\n[5] Parameter checks\n");
    Adc_StartGroupConversion(0U);
    CHECK(lastDev(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_BUFFER_UNINIT), "Start w/o buffer: ADC_E_BUFFER_UNINIT (0x19)");
    CHECK(Adc_SetupResultBuffer(0U, NULL_PTR) == E_NOT_OK, "SetupResultBuffer(NULL) -> E_NOT_OK");
    CHECK(lastDev(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_PARAM_POINTER), "  ADC_E_PARAM_POINTER (0x14)");
    CHECK(Adc_SetupResultBuffer(5U, buf) == E_NOT_OK, "SetupResultBuffer(group 5) -> E_NOT_OK");
    CHECK(lastDev(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_PARAM_GROUP), "  ADC_E_PARAM_GROUP (0x15)");
    Adc_EnableGroupNotification(5U);
    CHECK(lastDev(ADC_ENABLE_GROUP_NOTIFICATION_API_ID, ADC_E_PARAM_GROUP), "EnableNotif(group 5): ADC_E_PARAM_GROUP");

    printf("\n[6] Normal conversion with notification\n");
    CHECK(Adc_SetupResultBuffer(AdcConf_AdcGroup_FanInput, buf) == E_OK, "SetupResultBuffer -> E_OK");
    devBefore = Det_GetErrorCount();
    Adc_EnableGroupNotification(AdcConf_AdcGroup_FanInput);
    CHECK(Adc_GroupRuntime[0].NotificationEnabled == TRUE, "notification enabled");
    Adc_StartGroupConversion(AdcConf_AdcGroup_FanInput);
    CHECK(Det_GetErrorCount() == devBefore, "no DET error on valid calls");
    CHECK(Adc_GroupRuntime[0].Status == ADC_BUSY, "status ADC_BUSY after start");
    CHECK(Adc_Sim_ReadReg(EVADC_GxQINR0_ADDR(0)) == 0x00000040UL, "G0QINR0 = 0x40 (ch 0, ENSI=1, RF=0, EXTR=0)");

    printf("\n[7] Runtime errors while busy\n");
    Adc_StartGroupConversion(AdcConf_AdcGroup_FanInput);
    CHECK(lastRun(ADC_START_GROUP_CONVERSION_API_ID, ADC_E_BUSY), "Start while busy: runtime ADC_E_BUSY (0x0B)");
    CHECK(Adc_SetupResultBuffer(AdcConf_AdcGroup_FanInput, buf) == E_NOT_OK, "SetupResultBuffer while busy -> E_NOT_OK");
    CHECK(lastRun(ADC_SETUP_RESULT_BUFFER_API_ID, ADC_E_BUSY), "  runtime ADC_E_BUSY (SWS_Adc_00433)");

    printf("\n[8] Hardware finishes (simulated result 2048)\n");
    Adc_Sim_CompleteConversion(0U, 0U, 2048U);
    CHECK(buf[0] == 2048U, "result buffer[0] = 2048");
    CHECK(Adc_GroupRuntime[0].Status == ADC_STREAM_COMPLETED, "status ADC_STREAM_COMPLETED (SWS_Adc_00325)");
    CHECK(g_notifCount == 1, "notification called exactly once");

    printf("\n[9] Restart from ADC_STREAM_COMPLETED (implicitly stopped group)\n");
    Adc_StartGroupConversion(AdcConf_AdcGroup_FanInput);
    CHECK(Adc_GroupRuntime[0].Status == ADC_BUSY, "restart accepted, ADC_BUSY");
    Adc_Sim_CompleteConversion(0U, 0U, 0xF123U);   /* upper bits must be masked */
    CHECK(buf[0] == 0x0123U, "only 12 result bits stored (SWS_Adc_00122)");
    CHECK(g_notifCount == 2, "second notification");

    printf("\n=== %d passed, %d failed ===\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
