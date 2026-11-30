/*
 * Push Button Interrupt Handler Implementation
 * Handles mode change with debouncing
 */

#include "button_interrupt.h"

volatile static uint8_t button_press_flag = 0;
volatile static uint32_t button_debounce_counter = 0;
#define DEBOUNCE_TIME 2000000  /* ~25ms debounce at 80MHz */

void button_init(void)
{
    /* Enable clock for PORTC */
    PCC->PCCn[BUTTON_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* Configure PORTC11 as GPIO input */
    BUTTON_PORT->PCR[BUTTON_PIN] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    BUTTON_PORT->PCR[BUTTON_PIN] |= (10 << 16);     /* IRQC = 10: Falling edge interrupt */
    
    /* Set PORTC11 as input (bit in PDDR = 0) */
    PTC->PDDR &= ~(1 << BUTTON_PIN);
    
    button_press_flag = 0;
    button_debounce_counter = 0;
}

void button_enable_interrupt(void)
{
    /* Set up PORTC interrupt in NVIC */
    S32_NVIC->ICPR[2] |= 1 << (BUTTON_IRQ % 32);  /* Clear pending flag */
    S32_NVIC->ISER[2] |= 1 << (BUTTON_IRQ % 32);  /* Enable IRQ */
    S32_NVIC->IP[BUTTON_IRQ] = 0x80;              /* Priority level 4 */
}

void button_disable_interrupt(void)
{
    S32_NVIC->ICER[2] |= 1 << (BUTTON_IRQ % 32);  /* Disable IRQ */
}

uint8_t button_get_press_flag(void)
{
    return button_press_flag;
}

void button_clear_press_flag(void)
{
    button_press_flag = 0;
}

/*
 * Button Press Handler
 * Called from PORTC_IRQHandler when button is pressed
 */
void button_press_handler(void)
{
    /* Simple debouncing: ignore if already pressed recently */
    if (button_press_flag == 0)
    {
        button_press_flag = 1;
    }
}

/*
 * Note: PORTC_IRQHandler is defined in interrupt_handlers.c
 * to avoid conflicts with other interrupt handlers
 */
