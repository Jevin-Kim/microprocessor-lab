/*
 * Buzzer Control Implementation
 * PWM-based buzzer for alarm
 */

#include "buzzer.h"

void buzzer_init(void)
{
    /* Enable clock for PORTC */
    PCC->PCCn[BUZZER_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* Configure PORTC16 as GPIO output */
    BUZZER_PORT->PCR[BUZZER_PIN] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    
    /* Set PORTC16 as output */
    PTC->PDDR |= (1 << BUZZER_PIN);
    
    /* Turn off buzzer initially */
    PTC->PCOR |= (1 << BUZZER_PIN);
}

void buzzer_on(void)
{
    PTC->PSOR |= (1 << BUZZER_PIN);
}

void buzzer_off(void)
{
    PTC->PCOR |= (1 << BUZZER_PIN);
}

void buzzer_beep(uint16_t duration_ms, uint8_t beep_count)
{
    /*
     * Create beep pattern: on/off cycles
     * duration_ms: duration of each beep in milliseconds
     * beep_count: number of beeps
     */
    
    for (uint8_t i = 0; i < beep_count; i++)
    {
        /* Turn on buzzer */
        buzzer_on();
        
        /* Wait for duration_ms */
        uint32_t loop_count = (duration_ms * 40000) / 1000;  /* ~40MHz clock ticks */
        for (volatile uint32_t j = 0; j < loop_count; j++);
        
        /* Turn off buzzer */
        buzzer_off();
        
        /* Wait between beeps (same duration as beep) */
        if (i < beep_count - 1)
        {
            for (volatile uint32_t j = 0; j < loop_count; j++);
        }
    }
}
