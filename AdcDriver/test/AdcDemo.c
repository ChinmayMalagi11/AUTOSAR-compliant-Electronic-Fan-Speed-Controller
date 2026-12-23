/*******************************************************************************
 * File:        AdcDemo.c
 * Description: First on-board test of the ADC driver in AURIX Development
 *              Studio. Call AdcDemo_Run() from core0_main() in Cpu0_Main.c,
 *              AFTER the existing watchdog/interrupt lines of the ADS
 *              template, instead of the empty while(1) loop.
 *
 * What to watch in the debugger (add to "Expressions"):
 *   AdcDemo_Result         - raw 12-bit value 0..4095, turn the pot
 *   AdcDemo_NotifCount     - increases every completed conversion
 *   AdcDemo_InitOk         - must be 1 after Adc_Init
 *   Det_ErrorLog / Det_RuntimeLog (static in Det.c) - should stay empty
 ******************************************************************************/

#include "Adc.h"
#include "Adc_Internal.h"   /* only to read Adc_DriverInitialized / status for the demo */
#include "Det.h"

volatile Adc_ValueGroupType AdcDemo_Result     = 0U;
volatile uint32             AdcDemo_NotifCount = 0U;
volatile uint8              AdcDemo_InitOk     = 0U;

static Adc_ValueGroupType AdcDemo_Buffer[1];        /* 1 channel in group 0 */
static volatile boolean   AdcDemo_Done = FALSE;

/* Notification configured in Adc_PBcfg.c - runs in INTERRUPT context */
void IoHwAb_AdcNotification0(void)
{
    AdcDemo_Result = AdcDemo_Buffer[0];
    AdcDemo_NotifCount++;
    AdcDemo_Done = TRUE;
}

void AdcDemo_Run(void)
{
    Det_Init();

    Adc_Init(&Adc_Config);
    AdcDemo_InitOk = (Adc_DriverInitialized == TRUE) ? 1U : 0U;
    if (AdcDemo_InitOk == 0U)
    {
        while (1) { }      /* breakpoint here: Adc_Init failed - see guide */
    }

    (void)Adc_SetupResultBuffer(AdcConf_AdcGroup_FanInput, AdcDemo_Buffer);
    Adc_EnableGroupNotification(AdcConf_AdcGroup_FanInput);

    /* The ADS template normally already enables interrupts
     * (IfxCpu_enableInterrupts()). If not, enable them here: */
#if defined(__TASKING__)
    __enable();
#endif

    while (1)
    {
        AdcDemo_Done = FALSE;
        Adc_StartGroupConversion(AdcConf_AdcGroup_FanInput);

        while (AdcDemo_Done == FALSE)
        {
            /* wait for the EVADC interrupt (a few microseconds) */
        }

        /* crude ~ms pause so the value is easy to watch; the real project
         * uses the OS 10 ms task instead */
        {
            volatile uint32 d;
            for (d = 0U; d < 100000UL; d++) { }
        }
    }
}
