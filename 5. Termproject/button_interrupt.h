/*
 * Push Button Interrupt Handler Header
 * Purpose: Handle mode change interrupt from push button
 */

#ifndef BUTTON_INTERRUPT_H_
#define BUTTON_INTERRUPT_H_

#include "device_registers.h"

/* Button Pin Configuration */
#define BUTTON_PORT_INDEX PCC_PORTC_INDEX
#define BUTTON_PORT       PORTC
#define BUTTON_PIN        11

/* Interrupt configuration */
#define BUTTON_IRQ        78  /* GPIO PORTC IRQ number */

/* Function prototypes */
void button_init(void);
void button_enable_interrupt(void);
void button_disable_interrupt(void);
uint8_t button_get_press_flag(void);    /* Returns 1 if button was pressed, 0 otherwise */
void button_clear_press_flag(void);
void PORTC_IRQHandler(void);            /* IRQ handler for PORTC */

#endif /* BUTTON_INTERRUPT_H_ */
