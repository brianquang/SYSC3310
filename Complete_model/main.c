#include "msp.h"
#include "complete_model.h"
#include <stdint.h>


/* ======================================================================== */
/* Simulation clock                                                         */
/* ======================================================================== */

/* Global simulation time in milliseconds */
volatile uint32_t g_time_ms = 0U;


/* SysTick interrupt: called every 1 ms */
void SysTick_Handler(void)
{
    g_time_ms++;
}


/* ======================================================================== */
/* Hardware initialization                                                  */
/* ======================================================================== */

void hw_init(void)
{
    /* Stop Watchdog Timer */
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;


    /* ------------------------------------------------ */
    /* Red LED1: P1.0                                   */
    /* ------------------------------------------------ */

    P1->SEL0 &= (uint8_t)~SIGNAL_LED_PIN;
    P1->SEL1 &= (uint8_t)~SIGNAL_LED_PIN;

    P1->DIR |= SIGNAL_LED_PIN;

    P1->OUT &= (uint8_t)~SIGNAL_LED_PIN;


    /* ------------------------------------------------ */
    /* Green RGB LED2: P2.1                             */
    /* ------------------------------------------------ */

    P2->SEL0 &= (uint8_t)~BEAM_LED_PIN;
    P2->SEL1 &= (uint8_t)~BEAM_LED_PIN;

    P2->DIR |= BEAM_LED_PIN;

    P2->OUT &= (uint8_t)~BEAM_LED_PIN;


    /* ------------------------------------------------ */
    /* Blue RGB LED2: P2.2 (IDU idu_out)                */
    /* ------------------------------------------------ */

    P2->SEL0 &= (uint8_t)~IDU_LED_PIN;
    P2->SEL1 &= (uint8_t)~IDU_LED_PIN;

    P2->DIR |= IDU_LED_PIN;

    P2->OUT &= (uint8_t)~IDU_LED_PIN;
		
		
    /* ------------------------------------------------ */
    /* SysTick: 1 ms interrupt                          */
    /* ------------------------------------------------ */

    SystemCoreClockUpdate();

    SysTick_Config(SystemCoreClock / TICKS_PER_SECOND);


    /* Enable interrupts */
    __enable_irq();
}


/* ======================================================================== */
/* Main program                                                             */
/* ======================================================================== */

int main(void)
{
    uint32_t tn;

    /* Initialize hardware */
    hw_init();

    /* Initialize both models */
    mc_init(g_time_ms);


    while (1)
    {
        /* Find the earliest scheduled event */
        if (!mc_next_time(&tn))
        {
            __WFI();
            continue;
        }

        /* Sleep until simulation time reaches tn */
        while ((int32_t)(g_time_ms - tn) < 0)
        {
            __WFI();
        }

        /* Execute the next event */
        mc_step(tn);
    }
}
