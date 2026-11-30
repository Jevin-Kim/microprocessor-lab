/*
 * LED PWM Control Implementation
 * Uses TPM2 (Timer PWM Module) for brightness control
 */

#include "led_control.h"
#include "clocks_and_modes.h"

static uint8_t current_brightness = 50;  /* Default 50% brightness */

void LED_init(void)
{
    /* Enable clock for PORTC */
    PCC->PCCn[LED_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* Configure PORTC0 as GPIO/PWM */
    LED_PORT->PCR[LED_PIN] = PORT_PCR_MUX(3);  /* MUX = 3: TPM2_CH0 alternate function */
    
    /* Enable clock for TPM2 */
    PCC->PCCn[LED_PWM_MOD_INDEX] &= ~PCC_PCCn_CGC_MASK;
    PCC->PCCn[LED_PWM_MOD_INDEX] |= PCC_PCCn_PCS(6);  /* Clock source: SPLL2_DIV2_CLK */
    PCC->PCCn[LED_PWM_MOD_INDEX] |= PCC_PCCn_CGC_MASK;  /* Enable clock */
    
    /* Configure TPM2 for PWM */
    LED_PWM_MOD->SC = 0;  /* Disable timer during setup */
    
    /* Set PWM period: 20ms (50Hz) for 80MHz clock with prescaler 128 */
    /* Period = MOD / (clock / prescaler) = MOD / (80MHz / 128) = MOD / 625kHz */
    /* For 20ms: MOD = 625k * 0.02 = 12500 */
    LED_PWM_MOD->MOD = 12500;
    
    /* Configure channel 0 for PWM edge-aligned, high-true pulses */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnSC = 0;
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnSC |= (TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK);
    
    /* Set initial duty cycle (50%) */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnV = (12500 * current_brightness) / 100;
    
    /* Configure TPM: prescaler = 128, up-counting, enable TPM */
    LED_PWM_MOD->SC = TPM_SC_PS(7);  /* Prescaler = 128 (2^7) */
    LED_PWM_MOD->SC |= TPM_SC_CMOD(1);  /* Enable TPM clock */
}

void LED_set_brightness(uint8_t duty_cycle)
{
    if (duty_cycle > 100)
        duty_cycle = 100;
    
    current_brightness = duty_cycle;
    
    /* Update PWM duty cycle */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnV = (LED_PWM_MOD->MOD * duty_cycle) / 100;
}

void LED_on(void)
{
    LED_set_brightness(100);  /* 100% brightness */
}

void LED_off(void)
{
    LED_set_brightness(0);    /* 0% brightness */
}

uint8_t LED_get_brightness(void)
{
    return current_brightness;
}
