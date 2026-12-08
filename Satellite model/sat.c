
#include "sat.h"

/* State durations in milliseconds */
#define PASSIVE_TIME_MS       3000U
#define ILLUMINATE_TIME_MS    2000U


/* ------------------------------------------------ */
/* Time Advance Function                            */
/* ------------------------------------------------ */

uint32_t sat_ta(satellite_state_t state)
{
    if (state == STATE_PASSIVE)
    {
        return PASSIVE_TIME_MS;
    }

    return ILLUMINATE_TIME_MS;
}


/* ------------------------------------------------ */
/* State Transition Function                        */
/* ------------------------------------------------ */

satellite_state_t sat_transition(satellite_state_t state)
{
    if (state == STATE_PASSIVE)
    {
        return STATE_ILLUMINATE;
    }

    return STATE_PASSIVE;
}


/* ------------------------------------------------ */
/* Output Function                                  */
/* ------------------------------------------------ */

beam_t sat_output(satellite_state_t state)
{
    if (state == STATE_PASSIVE)
    {
        return BEAM_ON;
    }

    return BEAM_OFF;
}
