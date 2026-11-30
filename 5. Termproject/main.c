/*
 * Smart LED Lighting System - Termproject
 * Features:
 * - Mode 0: Auto (CdS sensor controls brightness)
 * - Mode 1: Manual (Potentiometer controls brightness)
 * - Mode 2: Custom (Fixed brightness)
 * - Mode 3: Timer (Countdown timer with LED control and buzzer)
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"
#include "led_control.h"
#include "sensor.h"
#include "display.h"
#include "timer_control.h"
#include "button_interrupt.h"
#include "buzzer.h"
#include "mode_manager.h"

/* Global variables */
volatile uint32_t main_loop_counter = 0;
volatile uint32_t display_update_counter = 0;

void WDOG_disable(void)
{
    WDOG->CNT = 0xD928C520;      /* Unlock watchdog */
    WDOG->TOVAL = 0x0000FFFF;    /* Maximum timeout value */
    WDOG->CS = 0x00002100;       /* Disable watchdog */
}

void system_init(void)
{
    WDOG_disable();              /* Disable watchdog */
    SOSC_init_8MHz();            /* Initialize system oscillator for 8 MHz */
    SPLL_init_160MHz();          /* Initialize SPLL to 160 MHz */
    NormalRUNmode_80MHz();       /* Init clocks: 80 MHz sysclk, 40 MHz bus, 20 MHz flash */
    
    /* Initialize all modules */
    ADC_init();                  /* Initialize ADC for sensors */
    LED_init();                  /* Initialize LED PWM control */
    sensor_init();               /* Initialize sensor inputs */
    display_init();              /* Initialize 7-segment display */
    timer_init();                /* Initialize timer for Mode 3 */
    button_init();               /* Initialize push button with interrupt */
    buzzer_init();               /* Initialize buzzer */
    mode_manager_init();         /* Initialize mode manager */
    
    button_enable_interrupt();   /* Enable push button interrupt */
}

int main(void)
{
    system_init();
    
    /* Main loop */
    while (1)
    {
        main_loop_counter++;
        
        /* Check for mode change (button press) every ~100ms */
        if (main_loop_counter % 4000000 == 0)
        {
            if (button_get_press_flag())
            {
                mode_manager_next_mode();
                button_clear_press_flag();
            }
        }
        
        /* Update current mode every ~100ms */
        if (main_loop_counter % 4000000 == 0)
        {
            mode_manager_update();
        }
        
        /* Display update every ~20ms for multiplexing */
        display_update_counter++;
        if (display_update_counter >= 800000)
        {
            display_update_counter = 0;
            
            mode_t current_mode = mode_manager_get_current_mode();
            
            if (current_mode == MODE_TIMER)
            {
                /* Display remaining time for timer mode */
                uint16_t remaining = timer_get_remaining();
                display_number(remaining);  /* Display minutes */
            }
            else
            {
                /* Display mode number (0-3) */
                display_mode((uint8_t)current_mode);
            }
        }
        
        /* Check if timer expired in Mode 3 */
        if (main_loop_counter % 1000000 == 0)
        {
            mode_t current_mode = mode_manager_get_current_mode();
            
            if (current_mode == MODE_TIMER && timer_is_expired())
            {
                buzzer_beep(500, 3);    /* 500ms beep, 3 times */
                LED_off();              /* Turn off LED */
                timer_clear_flag();
            }
        }
    }
    
    return 0;
}
