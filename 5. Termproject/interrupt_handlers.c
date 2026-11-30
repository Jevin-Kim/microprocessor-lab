/*
 * Interrupt Handlers Centralized
 * All IRQ handlers defined here to avoid conflicts
 */

#include "device_registers.h"
#include "timer_control.h"
#include "button_interrupt.h"

/*
 * LPIT0 Channel 1 Interrupt Handler
 * Called every 1 second for timer countdown
 */
void LPIT0_Ch1_IRQHandler(void)
{
    /* Clear interrupt flag */
    LPIT0->MSR |= LPIT_MSR_TIF1_MASK;
    
    /* Call timer control handler */
    extern void timer_countdown_handler(void);
    timer_countdown_handler();
}

/*
 * PORTC Interrupt Handler
 * Handles button press on PORTC11
 */
void PORTC_IRQHandler(void)
{
    /* Check if interrupt is from PORTC11 (button) */
    if (PORTC->PCR[11] & PORT_PCR_ISF_MASK)
    {
        /* Clear the interrupt flag */
        PORTC->PCR[11] |= PORT_PCR_ISF_MASK;
        
        /* Call button handler */
        extern void button_press_handler(void);
        button_press_handler();
    }
}
