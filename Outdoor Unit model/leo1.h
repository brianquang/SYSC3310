
#ifndef ODU_H
#define ODU_H

#include <stdint.h>
#include <stdbool.h>

/* Model parameters (milliseconds) */
#define ACQUIRE_LOCK_TIME_MS   2000U
#define RELEASE_LOCK_TIME_MS   1000U

#define TA_INFINITY            UINT32_MAX

#define BEAM_IN_DEBOUNCE_MS    20U

/* ODU states */
typedef enum {
    PASSIVE = 0,
    ACQUIRE_LOCK,
    TX_RX,
    RELEASE_LOCK
} odu_t;

/* Input values */
typedef enum {
    BEAM_OFF = 0,
    BEAM_ON  = 1
} beam_t;

/* Output values */
typedef enum {
    SIGNAL_OFF = 0,
    SIGNAL_ON  = 1
} signal_t;

/* Output port */
void signal_out(signal_t value);

/* ODU transition functions */
odu_t odu_transition(odu_t s);
odu_t odu_input_transition(odu_t s, beam_t x);

void odu_output(odu_t s);

uint32_t odu_ta(odu_t s);

#endif
