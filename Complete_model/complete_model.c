#include "msp.h"
#include "complete_model.h"


/* ======================================================================== */
/* Simulation clock                                                         */
/* ======================================================================== */

extern volatile uint32_t g_time_ms;


/* ======================================================================== */
/* Scheduling function                                                      */
/* ======================================================================== */

static void sched_set(sched_t *sc, uint32_t now, uint32_t ta)
{
    sc->t_last = now;

    if (ta == TA_INFINITY)
    {
        sc->scheduled = false;
    }
    else
    {
        sc->t_next = now + ta;
        sc->scheduled = true;
    }
}


/* ======================================================================== */
/* Satellite model                                                          */
/* ======================================================================== */

/* Satellite output function */
static onoff_t sat_output(sat_state_t s)
{
    if (s == SAT_PASSIVE)
    {
        return ON;
    }

    return OFF;
}


/* Satellite transition function */
static sat_state_t sat_transition(sat_state_t s)
{
    if (s == SAT_PASSIVE)
    {
        return SAT_ILLUMINATE;
    }

    return SAT_PASSIVE;
}


/* Satellite time advance function */
static uint32_t sat_ta(sat_state_t s)
{
    if (s == SAT_PASSIVE)
    {
        return SAT_PASSIVE_TIME_MS;
    }

    return SAT_ILLUMINATE_TIME_MS;
}


/* ======================================================================== */
/* ODU model                                                                */
/* ======================================================================== */

/* ODU input transition function */
static odu_state_t odu_input(odu_state_t s, onoff_t beam)
{
    switch (s)
    {
        case ODU_PASSIVE:

            if (beam == ON)
            {
                return ODU_ACQUIRE_LOCK;
            }

            break;


        case ODU_TX_RX:

            if (beam == OFF)
            {
                return ODU_RELEASE_LOCK;
            }

            break;


        default:
            break;
    }

    return s;
}


/* ODU output function */
static onoff_t odu_output(odu_state_t s)
{
    if (s == ODU_ACQUIRE_LOCK)
    {
        return ON;
    }

    if (s == ODU_RELEASE_LOCK)
    {
        return OFF;
    }

    return OFF;
}


/* ODU transition function */
static odu_state_t odu_transition(odu_state_t s)
{
    if (s == ODU_ACQUIRE_LOCK)
    {
        return ODU_TX_RX;
    }

    return ODU_PASSIVE;
}


/* ODU time advance function */
static uint32_t odu_ta(odu_state_t s)
{
    switch (s)
    {
        case ODU_ACQUIRE_LOCK:
            return ODU_ACQUIRE_LOCK_TIME_MS;

        case ODU_RELEASE_LOCK:
            return ODU_RELEASE_LOCK_TIME_MS;

        case ODU_PASSIVE:
        case ODU_TX_RX:
        default:
            return TA_INFINITY;
    }
}


/* ======================================================================== */
/* Multicomponent model                                                     */
/* ======================================================================== */

/* Satellite state and scheduling */
static sat_state_t g_sat;
static sched_t g_sat_sched;

/* ODU state and scheduling */
static odu_state_t g_odu;
static sched_t g_odu_sched;

/* IDU state and scheduling */
static idu_state_t g_idu;
static sched_t g_idu_sched;
/* ======================================================================== */
/* Output functions                                                         */
/* ======================================================================== */

/* ODU signal_out -> Red LED1 (P1.0) */
static void mc_signal_out(onoff_t value)
{
    if (value == ON)
    {
        P1->OUT |= SIGNAL_LED_PIN;
    }
    else
    {
        P1->OUT &= (uint8_t)~SIGNAL_LED_PIN;
    }
}

/* IDU input: ODU signal_out -> IDU signal_in1 */
static idu_state_t idu_input(idu_state_t s, onoff_t signal)
{
    switch (s)
    {
        case IDU_PASSIVE:
            if (signal == ON)
                return IDU_CONNECTING;
            break;

        case IDU_MOD_DEMOD:
            if (signal == OFF)
                return IDU_DISCONNECTING;
            break;

        case IDU_CONNECTING:
            /* If the signal drops before connecting finishes, cancel. */
            if (signal == OFF)
                return IDU_PASSIVE;
            break;

        case IDU_DISCONNECTING:
            /* If the signal returns, cancel disconnection. */
            if (signal == ON)
                return IDU_MOD_DEMOD;
            break;

        default:
            break;
    }

    return s;
}

static onoff_t idu_output(idu_state_t s)
{
    if (s == IDU_CONNECTING)
        return ON;

    if (s == IDU_DISCONNECTING)
        return OFF;

    return OFF;
}

static idu_state_t idu_transition(idu_state_t s)
{
    if (s == IDU_CONNECTING)
        return IDU_MOD_DEMOD;

    if (s == IDU_DISCONNECTING)
        return IDU_PASSIVE;

    return s;
}

static uint32_t idu_ta(idu_state_t s)
{
    switch (s)
    {
        case IDU_CONNECTING:
            return IDU_CONNECTING_TIME_MS;

        case IDU_DISCONNECTING:
            return IDU_DISCONNECTING_TIME_MS;

        case IDU_PASSIVE:
        case IDU_MOD_DEMOD:
        default:
            return TA_INFINITY;
    }
}

static void show_idu_output(onoff_t value)
{
    if (value == ON)
        P2->OUT |= IDU_LED_PIN;
    else
        P2->OUT &= (uint8_t)~IDU_LED_PIN;
}

static void route_odu_signal_to_idu(onoff_t signal, uint32_t now)
{
    idu_state_t previous = g_idu;

    g_idu = idu_input(g_idu, signal);

    if (g_idu != previous)
        sched_set(&g_idu_sched, now, idu_ta(g_idu));
}

/* Satellite beam_out -> Green LED2 (P2.1) */
static void show_beam(onoff_t value)
{
    if (value == ON)
    {
        P2->OUT |= BEAM_LED_PIN;
    }
    else
    {
        P2->OUT &= (uint8_t)~BEAM_LED_PIN;
    }
}


/* ======================================================================== */
/* Route Satellite output to ODU input                                      */
/* ======================================================================== */

static void route_beam_to_odu(onoff_t beam, uint32_t now)
{
    odu_state_t previous = g_odu;

    /* Send Satellite beam to ODU */
    g_odu = odu_input(g_odu, beam);

    /* Reschedule only if ODU state changed */
    if (g_odu != previous)
    {
        sched_set(&g_odu_sched, now, odu_ta(g_odu));
    }
}


/* ======================================================================== */
/* Initialize multicomponent model                                          */
/* ======================================================================== */

void mc_init(uint32_t now)
{
    /* Initialize Satellite */
    g_sat = SAT_PASSIVE;

    sched_set(&g_sat_sched, now, sat_ta(g_sat));

    show_beam(OFF);


    /* Initialize ODU */
    g_odu = ODU_PASSIVE;

    sched_set(&g_odu_sched, now, odu_ta(g_odu));

    mc_signal_out(OFF);
	
	    /* Initialize IDU */
    g_idu = IDU_PASSIVE;
    sched_set(&g_idu_sched, now, idu_ta(g_idu));
    show_idu_output(OFF);
}


/* ======================================================================== */
/* Find the earliest scheduled event                                        */
/* ======================================================================== */

bool mc_next_time(uint32_t *tn)
{
    bool found = false;

    /* Check Satellite event */
    if (g_sat_sched.scheduled)
    {
        *tn = g_sat_sched.t_next;
        found = true;
    }

    /* Check ODU event */
    if (g_odu_sched.scheduled)
    {
        if (!found ||
            (int32_t)(g_odu_sched.t_next - *tn) < 0)
        {
            *tn = g_odu_sched.t_next;
            found = true;
        }
    }
		
		/* Check IDU event */
    if (g_idu_sched.scheduled)
    {
        if (!found ||
            (int32_t)(g_idu_sched.t_next - *tn) < 0)
        {
            *tn = g_idu_sched.t_next;
            found = true;
        }
    }

    return found;
}


/* ======================================================================== */
/* Execute one multicomponent event                                         */
/* ======================================================================== */

void mc_step(uint32_t tn)
{
    bool run_sat;
    bool run_odu;
    bool run_idu;

    onoff_t beam = OFF;
    onoff_t signal = OFF;

    run_sat = g_sat_sched.scheduled &&
              (g_sat_sched.t_next == tn);

    run_odu = g_odu_sched.scheduled &&
              (g_odu_sched.t_next == tn);

    run_idu = g_idu_sched.scheduled &&
              (g_idu_sched.t_next == tn);

    /* Produce outputs from the states that are ending. */
    if (run_sat)
    {
        beam = sat_output(g_sat);
        show_beam(beam);
    }

    if (run_odu)
    {
        signal = odu_output(g_odu);
        mc_signal_out(signal);
    }

    if (run_idu)
    {
        show_idu_output(idu_output(g_idu));
    }

    /* Pass the satellite beam to the ODU. */
    if (run_sat)
        route_beam_to_odu(beam, tn);

    /* Complete scheduled internal transitions. */
    if (run_sat)
    {
        g_sat = sat_transition(g_sat);
        sched_set(&g_sat_sched, tn, sat_ta(g_sat));
    }

    if (run_odu)
    {
        g_odu = odu_transition(g_odu);
        sched_set(&g_odu_sched, tn, odu_ta(g_odu));
    }

    if (run_idu)
    {
        g_idu = idu_transition(g_idu);
        sched_set(&g_idu_sched, tn, idu_ta(g_idu));
    }

    /* Pass the ODU signal_out to the IDU signal_in1. */
    if (run_odu)
		{
        route_odu_signal_to_idu(signal, tn);
		}
}
