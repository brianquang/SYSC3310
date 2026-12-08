

#include "msp.h"
#include "sat.h"
#include <stdint.h>

/* Red LED: P1.0 */
#define RED_LED_PORT    P1
#define RED_LED_PIN     BIT0

/* Clock resolution */
#define TICKS_PER_SECOND 1000U

/* Simulation clock */
volatile uint32_t g_sim_time_ms = 0U;

/* ------------------------------------------------ */
/* SysTick Interrupt                                */
/* ------------------------------------------------ */

void SysTick_Handler(void)
{
    g_sim_time_ms++;
}


/* ------------------------------------------------ */
/* LED Output Function                              */
/* ------------------------------------------------ */

void beam_out(beam_t value)
{
    if (value == BEAM_ON)
    {
        RED_LED_PORT->OUT |= RED_LED_PIN;
    }
    else
    {
        RED_LED_PORT->OUT &= (uint8_t)~RED_LED_PIN;
    }
}


/* ------------------------------------------------ */
/* Hardware Initialization                          */
/* ------------------------------------------------ */

void hw_init(void)
{
    /* Stop Watchdog Timer */
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    /* Configure P1.0 as GPIO */
    RED_LED_PORT->SEL0 &= (uint8_t)~RED_LED_PIN;
    RED_LED_PORT->SEL1 &= (uint8_t)~RED_LED_PIN;

    /* Configure P1.0 as output */
    RED_LED_PORT->DIR |= RED_LED_PIN;

    /* Initially turn LED OFF */
    RED_LED_PORT->OUT &= (uint8_t)~RED_LED_PIN;

    /* Configure SysTick for 1 ms interrupts */
    SystemCoreClockUpdate();

    SysTick_Config(SystemCoreClock / TICKS_PER_SECOND);

    /* Enable interrupts */
    __enable_irq();
}


/* ------------------------------------------------ */
/* Main Program                                     */
/* ------------------------------------------------ */

int main(void)
{
    satellite_state_t state;
    beam_t output;

    uint32_t next_event_time;

    /* Initialize hardware */
    hw_init();

    /* Initial state: passive */
    state = STATE_PASSIVE;

    /* Initially beam OFF */
    beam_out(BEAM_OFF);

    /* Schedule first event */
    next_event_time = g_sim_time_ms + sat_ta(state);


    while (1)
    {
        /* Wait until the next scheduled event */
        while ((int32_t)(g_sim_time_ms - next_event_time) < 0)
        {
            __WFI();
        }

        /* Get satellite output */
        output = sat_output(state);

        /* Update LED */
        beam_out(output);

        /* Change satellite state */
        state = sat_transition(state);

        /* Schedule next event */
        next_event_time += sat_ta(state);
    }
}
