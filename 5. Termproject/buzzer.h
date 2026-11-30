/*
 * Buzzer Control Header
 * Purpose: Sound alarm when timer expires
 */

#ifndef BUZZER_H_
#define BUZZER_H_

#include "device_registers.h"

/* Buzzer Pin Configuration */
#define BUZZER_PORT_INDEX PCC_PORTC_INDEX
#define BUZZER_PORT       PORTC
#define BUZZER_PIN        16

/* Function prototypes */
void buzzer_init(void);
void buzzer_on(void);
void buzzer_off(void);
void buzzer_beep(uint16_t duration_ms, uint8_t beep_count);  /* Beep pattern on timer expiry */

#endif /* BUZZER_H_ */
