/*
 * Mode Manager Implementation
 * Manages 4 operating modes and state transitions
 */

#include "mode_manager.h"
#include "led_control.h"
#include "sensor.h"
#include "timer_control.h"

static mode_state_t mode_state = {
    .current_mode = MODE_AUTO,
    .brightness_auto = 50,
    .brightness_manual = 50,
    .brightness_custom = 75,
    .timer_minutes = 5,
    .led_on = 1
};

void mode_manager_init(void)
{
    /* Initialize with MODE_AUTO */
    mode_state.current_mode = MODE_AUTO;
    mode_state.led_on = 1;
    
    /* Set initial brightness */
    LED_set_brightness(mode_state.brightness_auto);
}

mode_t mode_manager_get_current_mode(void)
{
    return mode_state.current_mode;
}

void mode_manager_set_mode(mode_t new_mode)
{
    if (new_mode > MODE_TIMER)
        return;
    
    /* Stop timer if switching away from timer mode */
    if (mode_state.current_mode == MODE_TIMER)
    {
        timer_stop();
    }
    
    mode_state.current_mode = new_mode;
    
    /* Start timer if switching to timer mode */
    if (new_mode == MODE_TIMER)
    {
        timer_start(mode_state.timer_minutes);
    }
}

void mode_manager_next_mode(void)
{
    mode_t next_mode = (mode_state.current_mode + 1) % 4;
    mode_manager_set_mode(next_mode);
}

void mode_manager_update(void)
{
    if (mode_state.led_on == 0)
        return;
    
    uint8_t brightness = 50;  /* Default fallback */
    
    switch (mode_state.current_mode)
    {
        case MODE_AUTO:
            /* Read CdS sensor and adjust brightness */
            {
                uint16_t cds_value = read_cds_sensor();
                brightness = cds_to_brightness(cds_value);
                mode_state.brightness_auto = brightness;
            }
            break;
        
        case MODE_MANUAL:
            /* Read potentiometer and adjust brightness */
            {
                uint16_t pot_value = read_potentiometer();
                brightness = adc_to_brightness(pot_value);
                mode_state.brightness_manual = brightness;
            }
            break;
        
        case MODE_CUSTOM:
            /* Use preset brightness */
            brightness = mode_state.brightness_custom;
            break;
        
        case MODE_TIMER:
            /* Use preset brightness while counting down */
            brightness = mode_state.brightness_custom;
            break;
        
        default:
            brightness = 50;
            break;
    }
    
    /* Update LED brightness */
    LED_set_brightness(brightness);
}

void mode_manager_set_brightness(uint8_t brightness)
{
    if (brightness > 100)
        brightness = 100;
    
    /* Update brightness for current mode */
    switch (mode_state.current_mode)
    {
        case MODE_CUSTOM:
        case MODE_TIMER:
            mode_state.brightness_custom = brightness;
            break;
        default:
            break;
    }
}

uint8_t mode_manager_get_brightness(void)
{
    switch (mode_state.current_mode)
    {
        case MODE_AUTO:
            return mode_state.brightness_auto;
        case MODE_MANUAL:
            return mode_state.brightness_manual;
        case MODE_CUSTOM:
        case MODE_TIMER:
            return mode_state.brightness_custom;
        default:
            return 50;
    }
}
