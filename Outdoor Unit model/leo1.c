#include "leo1.h"

/* ------------------------------------------------------------------------ */
/* Transition functions                                                     */
/* ------------------------------------------------------------------------ */

odu_t odu_transition(odu_t s) {

    if (s == ACQUIRE_LOCK)
        return TX_RX;

    return PASSIVE;   /* from release_lock */
}

/* Input transition function */
odu_t odu_input_transition(odu_t s, beam_t x) {

    switch (s) {

    case PASSIVE:
        if (x == BEAM_ON)
            return ACQUIRE_LOCK;
        break;

    case TX_RX:
        if (x == BEAM_OFF)
            return RELEASE_LOCK;
        break;

    default:
        break;
    }

    return s;
}

/* Output function */
void odu_output(odu_t s) {

    if (s == ACQUIRE_LOCK) {
        signal_out(SIGNAL_ON);

    } else if (s == RELEASE_LOCK) {
        signal_out(SIGNAL_OFF);
    }
}

/* Time advance function ta (in ms) */
uint32_t odu_ta(odu_t s) {

    switch (s) {

    case ACQUIRE_LOCK:
        return ACQUIRE_LOCK_TIME_MS;

    case RELEASE_LOCK:
        return RELEASE_LOCK_TIME_MS;

    case PASSIVE:
    case TX_RX:
    default:
        return TA_INFINITY;
    }
}
