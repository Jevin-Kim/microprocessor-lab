/*
 * Mode Manager Header
 * Purpose: Manage 4 operating modes and state transitions
 */

#ifndef MODE_MANAGER_H_
#define MODE_MANAGER_H_

#include "device_registers.h"

/* Operating modes */
typedef enum {
    MODE_AUTO = 0,       /* Auto mode: CdS sensor controls brightness */
    MODE_MANUAL = 1,     /* Manual mode: Potentiometer controls brightness */
    MODE_CUSTOM = 2,     /* Custom mode: Fixed brightness */
    MODE_TIMER = 3       /* Timer mode: Timer countdown with preset brightness */
} mode_t;

/* Mode manager state */
typedef struct {
    mode_t current_mode;
    uint8_t brightness_auto;      /* Auto mode brightness */
    uint8_t brightness_manual;    /* Manual mode brightness */
    uint8_t brightness_custom;    /* Custom mode brightness */
    uint8_t timer_minutes;        /* Timer mode duration (minutes) */
    uint8_t led_on;               /* LED on/off flag */
} mode_state_t;

/* Function prototypes */
void mode_manager_init(void);
mode_t mode_manager_get_current_mode(void);
void mode_manager_set_mode(mode_t new_mode);
void mode_manager_next_mode(void);
void mode_manager_update(void);    /* Update brightness/state based on current mode */
void mode_manager_set_brightness(uint8_t brightness);
uint8_t mode_manager_get_brightness(void);

#endif /* MODE_MANAGER_H_ */
