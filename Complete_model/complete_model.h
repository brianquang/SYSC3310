#ifndef MULTICOMPONENT_H
#define MULTICOMPONENT_H

#include <stdint.h>
#include <stdbool.h>

/* ------------------------------------------------------------------------ */
/* Model parameters                                                         */
/* ------------------------------------------------------------------------ */

/* Satellite timing */
#define SAT_PASSIVE_TIME_MS       3000U
#define SAT_ILLUMINATE_TIME_MS    2000U

/* ODU timing */
#define ODU_ACQUIRE_LOCK_TIME_MS  2000U
#define ODU_RELEASE_LOCK_TIME_MS  1000U

/* Infinite time advance */
#define TA_INFINITY               UINT32_MAX

/* Clock resolution */
#define TICKS_PER_SECOND          1000U

/* IDU timing */
#define IDU_CONNECTING_TIME_MS     1000U
#define IDU_DISCONNECTING_TIME_MS  1000U

/* ------------------------------------------------------------------------ */
/* Pin definitions                                                          */
/* ------------------------------------------------------------------------ */

/* Red LED1: P1.0 (ODU signal_out) */
#define SIGNAL_LED_PIN    BIT0

/* Green RGB LED2: P2.1 (Satellite beam_out) */
#define BEAM_LED_PIN      BIT1

/* Blue RGB LED2: P2.2 (IDU idu_out) */
#define IDU_LED_PIN BIT2

/* ------------------------------------------------------------------------ */
/* Common types                                                             */
/* ------------------------------------------------------------------------ */

/* Common ON/OFF type */
typedef enum {
    OFF = 0,
    ON = 1
} onoff_t;


/* Satellite states */
typedef enum {
    SAT_PASSIVE = 0,
    SAT_ILLUMINATE
} sat_state_t;


/* ODU states */
typedef enum {
    ODU_PASSIVE = 0,
    ODU_ACQUIRE_LOCK,
    ODU_TX_RX,
    ODU_RELEASE_LOCK
} odu_state_t;


/* Scheduling data */
typedef struct {
    uint32_t t_last;
    uint32_t t_next;
    bool scheduled;
} sched_t;

typedef enum {
    IDU_PASSIVE = 0,
    IDU_CONNECTING,
    IDU_MOD_DEMOD,
    IDU_DISCONNECTING
} idu_state_t;

/* ------------------------------------------------------------------------ */
/* Simulation clock                                                         */
/* ------------------------------------------------------------------------ */

extern volatile uint32_t g_time_ms;


/* ------------------------------------------------------------------------ */
/* Hardware initialization                                                  */
/* ------------------------------------------------------------------------ */

void hw_init(void);


/* ------------------------------------------------------------------------ */
/* Multicomponent model functions                                           */
/* ------------------------------------------------------------------------ */

void mc_init(uint32_t now);

bool mc_next_time(uint32_t *tn);

void mc_step(uint32_t tn);

#endif
