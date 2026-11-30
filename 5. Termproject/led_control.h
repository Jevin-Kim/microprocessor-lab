/*
 * LED PWM Control Header
 * Purpose: LED brightness control using PWM
 */

#ifndef LED_CONTROL_H_
#define LED_CONTROL_H_

#include "device_registers.h"

/* LED PWM Configuration */
#define LED_PORT_INDEX    PCC_PORTC_INDEX
#define LED_PORT          PORTC
#define LED_PIN           0
#define LED_PWM_MOD       TPM2
#define LED_PWM_MOD_INDEX PCC_TPM2_INDEX
#define LED_PWM_CHANNEL   0

/* Function prototypes */
void LED_init(void);
void LED_set_brightness(uint8_t duty_cycle);  /* duty_cycle: 0-100 */
void LED_on(void);
void LED_off(void);
uint8_t LED_get_brightness(void);

#endif /* LED_CONTROL_H_ */
