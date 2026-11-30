/*
 * Timer Control Header
 * Purpose: Countdown timer using LPIT for Mode 3 (Timer mode)
 */

#ifndef TIMER_CONTROL_H_
#define TIMER_CONTROL_H_

#include "device_registers.h"

/* LPIT Configuration */
#define TIMER_MOD       LPIT0
#define TIMER_MOD_INDEX PCC_LPIT_INDEX
#define TIMER_CHANNEL   1  /* Use LPIT channel 1 for timer (channel 0 may be used for display)*/
#define TIMER_IRQ       49  /* LPIT IRQ number for channel 1 */

/* Timer states */
typedef enum {
    TIMER_STOPPED = 0,
    TIMER_RUNNING = 1
} timer_state_t;

/* Function prototypes */
void timer_init(void);
void timer_start(uint16_t minutes);    /* Start countdown timer (minutes) */
void timer_stop(void);
void timer_pause(void);
void timer_resume(void);
timer_state_t timer_get_state(void);
uint16_t timer_get_remaining(void);    /* Returns remaining time in seconds */
uint8_t timer_is_expired(void);        /* Returns 1 if timer expired, 0 otherwise */
void timer_clear_flag(void);

#endif /* TIMER_CONTROL_H_ */
