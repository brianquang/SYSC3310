

#ifndef SAT_H
#define SAT_H

#include <stdint.h>

/* Satellite states */
typedef enum {
    STATE_PASSIVE = 0,
    STATE_ILLUMINATE
} satellite_state_t;

/* Satellite beam output */
typedef enum {
    BEAM_OFF = 0,
    BEAM_ON = 1
} beam_t;

/* Time advance function */
uint32_t sat_ta(satellite_state_t state);

/* State transition function */
satellite_state_t sat_transition(satellite_state_t state);

/* Output function */
beam_t sat_output(satellite_state_t state);

#endif
