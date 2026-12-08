/* IDU atomic model on the MSP432P401R LaunchPad.
 * Inputs : signal_in1 <- button S1 (P1.1), signal_in2 <- button S2 (P1.4)
 *          (held = ON, released = OFF)
 * Output : idu_out -> red LED (LED1, P1.0)
 *
 * Behavior:
 * - First chain comes up: begin connecting.
 * - Connecting finishes: enter mod_demod and turn output ON.
 * - Last chain goes down: begin disconnecting.
 * - Disconnecting finishes: turn output OFF and return to passive.
 * - Chain changes during connecting/disconnecting are tracked.
 */
#include "msp.h"
#include <stdint.h>
#include <stdbool.h>

#define CONNECTING_TIME    1000U
#define DISCONNECTING_TIME 1000U
#define TA_INFINITY        UINT32_MAX

#define TICKS_PER_SECOND   1000U
#define DEBOUNCE_TIME      20U
#define IDU_LED_PIN        BIT0
#define BUTTON1_PIN        BIT1
#define BUTTON2_PIN        BIT4

typedef enum {
    IDU_PASSIVE = 0,
    IDU_CONNECTING,
    IDU_MOD_DEMOD,
    IDU_DISCONNECTING
} idu_state_t;

typedef enum { OFF = 0, ON = 1 } onoff_t;
typedef enum { SIGNAL_IN1 = 0, SIGNAL_IN2 = 1 } idu_port_t;

static bool g_chain_up[2];

static volatile uint32_t g_time_ms = 0U;
void SysTick_Handler(void)
{
    g_time_ms++;
}

typedef struct {
    uint32_t t_last;
    uint32_t t_next;
    bool scheduled;
} sched_t;

static void sched_set(sched_t *sc, uint32_t now, uint32_t ta)
{
    sc->t_last = now;

    if (ta == TA_INFINITY) {
        sc->scheduled = false;
    } else {
        sc->t_next = now + ta;
        sc->scheduled = true;
    }
}

static bool time_le(uint32_t a, uint32_t b)
{
    return (int32_t)(a - b) <= 0;
}

static void idu_out(onoff_t value)
{
    if (value == ON)
        P1->OUT |= IDU_LED_PIN;
    else
        P1->OUT &= (uint8_t)~IDU_LED_PIN;
}

typedef struct {
    uint8_t pin;
    onoff_t stable;
    onoff_t candidate;
    uint32_t count;
} debounce_t;

static debounce_t g_in[2] = {
    { BUTTON1_PIN, OFF, OFF, 0U },
    { BUTTON2_PIN, OFF, OFF, 0U }
};

static onoff_t pin_read(uint8_t pin)
{
    bool high = ((P1->IN & pin) != 0U);
    return high ? OFF : ON;
}

static bool in_poll(debounce_t *d, onoff_t *x)
{
    onoff_t level = pin_read(d->pin);

    if (level != d->candidate) {
        d->candidate = level;
        d->count = 0U;
        return false;
    }

    if (d->candidate == d->stable)
        return false;

    if (++d->count >= DEBOUNCE_TIME) {
        d->stable = d->candidate;
        *x = d->stable;
        return true;
    }

    return false;
}

static bool any_chain_up(void)
{
    return g_chain_up[0] || g_chain_up[1];
}

static idu_state_t idu_transition(idu_state_t s)
{
    switch (s) {
    case IDU_CONNECTING:
        return IDU_MOD_DEMOD;
    case IDU_DISCONNECTING:
        return IDU_PASSIVE;
    default:
        return s;
    }
}

static onoff_t idu_output(idu_state_t s)
{
    if (s == IDU_CONNECTING)
        return ON;
    if (s == IDU_DISCONNECTING)
        return OFF;
    if (s == IDU_MOD_DEMOD)
        return ON;
    return OFF;
}

static uint32_t idu_ta(idu_state_t s)
{
    switch (s) {
    case IDU_CONNECTING:
        return CONNECTING_TIME;
    case IDU_DISCONNECTING:
        return DISCONNECTING_TIME;
    default:
        return TA_INFINITY;
    }
}

/*
 * Input transition.
 *
 * Connecting:
 * - The first up chain starts connection.
 * - A chain coming up/down is tracked.
 * - If all chains go down, cancel connection and return passive.
 *
 * Mod_demod:
 * - Track every chain.
 * - The last chain going down starts disconnecting.
 *
 * Disconnecting:
 * - Track every chain.
 * - If a chain comes up before the timer expires, return to mod_demod.
 */
static idu_state_t idu_input_transition(idu_state_t s, idu_port_t p, onoff_t x)
{
    bool *mine = &g_chain_up[p];

    if (x == ON)
        *mine = true;
    else
        *mine = false;

    switch (s) {
    case IDU_PASSIVE:
        if (*mine && x == ON)
            return IDU_CONNECTING;
        break;

    case IDU_CONNECTING:
        if (!any_chain_up())
            return IDU_PASSIVE;
        break;

    case IDU_MOD_DEMOD:
        if (!any_chain_up())
            return IDU_DISCONNECTING;
        break;

    case IDU_DISCONNECTING:
        if (any_chain_up())
            return IDU_MOD_DEMOD;
        break;
    }

    return s;
}

static idu_state_t g_idu;
static sched_t g_sched;

static void step(uint32_t now)
{
    onoff_t x;
    int i;

    /* Internal event */
    if (g_sched.scheduled && time_le(g_sched.t_next, now)) {
        uint32_t t = g_sched.t_next;

        idu_out(idu_output(g_idu));
        g_idu = idu_transition(g_idu);

        sched_set(&g_sched, t, idu_ta(g_idu));
    }

    /* External events */
    for (i = 0; i < 2; i++) {
        if (in_poll(&g_in[i], &x)) {
            idu_state_t previous = g_idu;

            g_idu = idu_input_transition(
                g_idu,
                (idu_port_t)i,
                x);

            if (g_idu != previous)
                sched_set(&g_sched, now, idu_ta(g_idu));
        }
    }
}

static void hardware_init(void)
{
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    P1->SEL0 &= (uint8_t)~IDU_LED_PIN;
    P1->SEL1 &= (uint8_t)~IDU_LED_PIN;
    P1->DIR |= IDU_LED_PIN;
    P1->OUT &= (uint8_t)~IDU_LED_PIN;

    P1->SEL0 &= (uint8_t)~(BUTTON1_PIN | BUTTON2_PIN);
    P1->SEL1 &= (uint8_t)~(BUTTON1_PIN | BUTTON2_PIN);
    P1->DIR &= (uint8_t)~(BUTTON1_PIN | BUTTON2_PIN);
    P1->REN |= (BUTTON1_PIN | BUTTON2_PIN);
    P1->OUT |= (BUTTON1_PIN | BUTTON2_PIN);

    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock / TICKS_PER_SECOND);
    __enable_irq();
}

int main(void)
{
    uint32_t last_tick;

    hardware_init();

    g_idu = IDU_PASSIVE;
    g_chain_up[0] = false;
    g_chain_up[1] = false;

    idu_out(OFF);
    sched_set(&g_sched, g_time_ms, TA_INFINITY);

    last_tick = g_time_ms;

    for (;;) {
        while (last_tick != g_time_ms) {
            last_tick++;
            step(last_tick);
        }

        __WFI();
    }
}
