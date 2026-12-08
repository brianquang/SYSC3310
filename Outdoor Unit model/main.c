
#include "msp.h"
#include "leo1.h"

#include <stdint.h>
#include <stdbool.h>

/* ------------------------------------------------------------------------ */
/* Simulation clock                                                         */
/* ------------------------------------------------------------------------ */

#define TICKS_PER_SECOND       1000U

static volatile uint32_t g_sim_time_ms = 0U;

void SysTick_Handler(void) {
    g_sim_time_ms++;
}

/* ------------------------------------------------------------------------ */
/* Pin configuration                                                        */
/* ------------------------------------------------------------------------ */

#define BEAM_IN_SOURCE_BUTTON  1

#define RED_LED_PIN            BIT0

#if BEAM_IN_SOURCE_BUTTON
#define BEAM_IN_PIN            BIT1
#define BEAM_IN_ACTIVE_LOW     1
#else
#define BEAM_IN_PIN            BIT5
#define BEAM_IN_ACTIVE_LOW     0
#endif

/* ------------------------------------------------------------------------ */
/* Output port: signal_out -> red LED                                       */
/* ------------------------------------------------------------------------ */

void signal_out(signal_t value) {

    if (value == SIGNAL_ON) {
        P1->OUT |= RED_LED_PIN;
    } else {
        P1->OUT &= (uint8_t)~RED_LED_PIN;
    }
}

/* ------------------------------------------------------------------------ */
/* Input port: beam_in                                                      */
/* ------------------------------------------------------------------------ */

static beam_t beam_in_read(void) {

    bool high = ((P1->IN & BEAM_IN_PIN) != 0U);

#if BEAM_IN_ACTIVE_LOW
    return high ? BEAM_OFF : BEAM_ON;
#else
    return high ? BEAM_ON : BEAM_OFF;
#endif
}

/* Called once per tick.
   Returns true when a new debounced event arrives. */

static bool beam_in_poll(beam_t *x) {

    static beam_t stable = BEAM_OFF;
    static beam_t candidate = BEAM_OFF;
    static uint32_t count = 0U;

    beam_t level = beam_in_read();

    if (level != candidate) {
        candidate = level;
        count = 0U;
        return false;
    }

    if (candidate == stable)
        return false;

    if (++count >= BEAM_IN_DEBOUNCE_MS) {
        stable = candidate;
        *x = stable;
        return true;
    }

    return false;
}

/* ------------------------------------------------------------------------ */
/* State variables                                                          */
/* ------------------------------------------------------------------------ */

static odu_t g_state;

static uint32_t g_t_last;
static uint32_t g_t_next;

static bool g_scheduled;

/* ------------------------------------------------------------------------ */
/* Schedule the next internal event                                         */
/* ------------------------------------------------------------------------ */

static void schedule_next(void) {

    uint32_t ta = odu_ta(g_state);

    if (ta == TA_INFINITY) {
        g_scheduled = false;
    } else {
        g_t_next = g_t_last + ta;
        g_scheduled = true;
    }
}

/* ------------------------------------------------------------------------ */
/* One step at time 'now' (called once per 1 ms tick)                       */
/* ------------------------------------------------------------------------ */

static void _step(uint32_t now) {

    beam_t x;

    /* Output + transition */
    if (g_scheduled && (int32_t)(now - g_t_next) >= 0) {

        odu_output(g_state);

        g_state = odu_transition(g_state);

        g_t_last = g_t_next;

        schedule_next();
    }

    /* External input */
    if (beam_in_poll(&x)) {

        odu_t previous = g_state;

        g_state = odu_input_transition(g_state, x);

        if (g_state != previous) {

            g_t_last = now;

            schedule_next();
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Hardware initialization                                                  */
/* ------------------------------------------------------------------------ */

static void hw_init(void) {

    /* Stop the watchdog timer */
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    /* Red LED: P1.0 as GPIO output, initially off */
    P1->SEL0 &= (uint8_t)~RED_LED_PIN;
    P1->SEL1 &= (uint8_t)~RED_LED_PIN;

    P1->DIR |= RED_LED_PIN;
    P1->OUT &= (uint8_t)~RED_LED_PIN;

    /* beam_in: GPIO input */
    P1->SEL0 &= (uint8_t)~BEAM_IN_PIN;
    P1->SEL1 &= (uint8_t)~BEAM_IN_PIN;

    P1->DIR &= (uint8_t)~BEAM_IN_PIN;

    P1->REN |= BEAM_IN_PIN;

#if BEAM_IN_ACTIVE_LOW
    P1->OUT |= BEAM_IN_PIN;          /* Pull-up */
#else
    P1->OUT &= (uint8_t)~BEAM_IN_PIN; /* Pull-down */
#endif

    /* SysTick interrupt every 1 ms */
    SystemCoreClockUpdate();

    SysTick_Config(SystemCoreClock / TICKS_PER_SECOND);

    __enable_irq();
}

/* ------------------------------------------------------------------------ */
/* Main program                                                             */
/* ------------------------------------------------------------------------ */

int main(void) {

    uint32_t last_tick;

    hw_init();

    /* Initial state: passive, signal off */
    g_state = PASSIVE;

    signal_out(SIGNAL_OFF);

    g_t_last = g_sim_time_ms;

    schedule_next();

    last_tick = g_sim_time_ms;

    for (;;) {

        /* Process every tick that has elapsed */
        while (last_tick != g_sim_time_ms) {

            last_tick++;

            _step(last_tick);
        }

        /* Sleep until the next SysTick interrupt */
        __WFI();
    }
}
