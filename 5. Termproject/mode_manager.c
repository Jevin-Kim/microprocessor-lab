/*
 * 모드 관리자 구현
 * 4가지 동작 모드 및 상태 전환 관리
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
    /* 모드 0 (자동)으로 초기화 */
    mode_state.current_mode = MODE_AUTO;
    mode_state.led_on = 1;
    
    /* 초기 밝기 설정 */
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
    
    /* 타이머 모드에서 벗어날 때 타이머 중지 */
    if (mode_state.current_mode == MODE_TIMER)
    {
        timer_stop();
    }
    
    mode_state.current_mode = new_mode;
    
    /* 타이머 모드로 진입할 때 타이머 시작 */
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
    
    uint8_t brightness = 50;  /* 기본값 */
    
    switch (mode_state.current_mode)
    {
        case MODE_AUTO:
            /* CdS 센서를 읽고 밝기 조절 */
            {
                uint16_t cds_value = read_cds_sensor();
                brightness = cds_to_brightness(cds_value);
                mode_state.brightness_auto = brightness;
            }
            break;
        
        case MODE_MANUAL:
            /* 가변저항을 읽고 밝기 조절 */
            {
                uint16_t pot_value = read_potentiometer();
                brightness = adc_to_brightness(pot_value);
                mode_state.brightness_manual = brightness;
            }
            break;
        
        case MODE_CUSTOM:
            /* 프리셋 밝기 사용 */
            brightness = mode_state.brightness_custom;
            break;
        
        case MODE_TIMER:
            /* 카운트다운 중에 프리셋 밝기 사용 */
            brightness = mode_state.brightness_custom;
            break;
        
        default:
            brightness = 50;
            break;
    }
    
    /* LED 밝기 업데이트 */
    LED_set_brightness(brightness);
}

void mode_manager_set_brightness(uint8_t brightness)
{
    if (brightness > 100)
        brightness = 100;
    
    /* 현재 모드에 맞게 밝기 업데이트 */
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
