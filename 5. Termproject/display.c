/*
 * 7-Segment Display Control Implementation
 * Displays mode number (0-3) or timer countdown
 */

#include "display.h"

static const uint8_t segment_codes[10] = {
    0x7E,  /* 0 */
    0x0C,  /* 1 */
    0xB6,  /* 2 */
    0x9E,  /* 3 */
    0xCC,  /* 4 */
    0xDA,  /* 5 */
    0xFA,  /* 6 */
    0x4E,  /* 7 */
    0xFE,  /* 8 */
    0xCE   /* 9 */
};

static const uint8_t digit_select_pins[4] = {
    (1 << 8),   /* Position 0: PTD8 */
    (1 << 9),   /* Position 1: PTD9 */
    (1 << 10),  /* Position 2: PTD10 */
    (1 << 11)   /* Position 3: PTD11 */
};

void display_init(void)
{
    /* Enable clock for PORTD */
    PCC->PCCn[SEGMENT_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* Configure PTD1-PTD7 as GPIO outputs (segment data) */
    for (uint8_t i = 1; i <= 7; i++)
    {
        SEGMENT_PORT->PCR[i] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    }
    
    /* Configure PTD8-PTD11 as GPIO outputs (digit select) */
    for (uint8_t i = 8; i <= 11; i++)
    {
        SEGMENT_PORT->PCR[i] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    }
    
    /* Set all pins as outputs */
    PTD->PDDR |= 0x00000FFE;  /* PTD1-PTD11 as outputs */
    
    /* Turn off all segments initially */
    display_clear();
}

void display_digit(uint8_t digit, uint8_t position)
{
    if (digit > 9 || position > 3)
        return;
    
    /* Deselect all digits */
    for (uint8_t i = 0; i < 4; i++)
    {
        PTD->PCOR |= digit_select_pins[i];
    }
    
    /* Set segment data for selected digit */
    uint8_t segment_code = segment_codes[digit];
    PTD->PDOR = (PTD->PDOR & 0xFFFFF01) | (segment_code << 1);
    
    /* Select the target digit */
    PTD->PSOR |= digit_select_pins[position];
}

void display_number(uint16_t number)
{
    if (number > 9999)
        number = 9999;
    
    uint8_t digits[4];
    digits[3] = number % 10;
    digits[2] = (number / 10) % 10;
    digits[1] = (number / 100) % 10;
    digits[0] = (number / 1000) % 10;
    
    /* Display all 4 digits using multiplexing */
    for (uint8_t i = 0; i < 4; i++)
    {
        display_digit(digits[i], i);
        
        /* Short delay for multiplexing (10ms) */
        for (volatile uint32_t j = 0; j < 400000; j++);
    }
}

void display_mode(uint8_t mode)
{
    if (mode > 3)
        mode = 3;
    
    /* Display mode number on first digit only */
    display_digit(mode, 0);
    
    /* Clear other digits */
    for (uint8_t i = 1; i < 4; i++)
    {
        PTD->PCOR |= digit_select_pins[i];
    }
}

void display_clear(void)
{
    /* Clear all segments and digits */
    PTD->PDOR &= 0xFFFFF01;  /* Clear bits 1-11 */
    PTD->PCOR |= 0x00000FF0; /* Deselect all digits (PTD8-PTD11) */
}
