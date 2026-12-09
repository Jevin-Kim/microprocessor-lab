/*
 * 스마트 LED 조명 시스템 - 텀프로젝트
 * 기능:
 * - 모드 0: 자동 (CdS 센서가 밝기 제어)
 * - 모드 1: 수동 (가변저항이 밝기 제어)
 * - 모드 2: 사용자정의 (고정 밝기)
 * - 모드 3: 타이머 (카운트다운 타이머, LED 제어, 부저)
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

/* 전역 변수 */
volatile uint32_t main_loop_counter = 0;
volatile uint32_t display_update_counter = 0;

void WDOG_disable(void)
{
    WDOG->CNT = 0xD928C520;      /* 워치독 언락 */
    WDOG->TOVAL = 0x0000FFFF;    /* 최대 타임아웃 값 */
    WDOG->CS = 0x00002100;       /* 워치독 비활성화 */
}

void system_init(void)
{
    WDOG_disable();              /* 워치독 비활성화 */
    SOSC_init_8MHz();            /* 시스템 오실레이터 8 MHz 초기화 */
    SPLL_init_160MHz();          /* SPLL 160 MHz 초기화 */
    NormalRUNmode_80MHz();       /* 클록 초기화: 80 MHz sysclk, 40 MHz bus, 20 MHz flash */
    
    /* 모든 모듈 초기화 */
    ADC_init();                  /* 센서용 ADC 초기화 */
    LED_init();                  /* LED PWM 제어 초기화 */
    sensor_init();               /* 센서 입력 초기화 */
    display_init();              /* 7-SEG 디스플레이 초기화 */
    timer_init();                /* 모드 3용 타이머 초기화 */
    button_init();               /* 푸시 버튼 인터럽트 초기화 */
    buzzer_init();               /* 부저 초기화 */
    mode_manager_init();         /* 모드 관리자 초기화 */
    
    button_enable_interrupt();   /* 푸시 버튼 인터럽트 활성화 */
}

int main(void)
{
    system_init();
    
    /* 메인 루프 */
    while (1)
    {
        main_loop_counter++;
        
        /* 약 100ms마다 모드 변경 확인 (버튼 누름) */
        if (main_loop_counter % 4000000 == 0)
        {
            if (button_get_press_flag())
            {
                mode_manager_next_mode();
                button_clear_press_flag();
            }
        }
        
        /* 약 100ms마다 현재 모드 업데이트 */
        if (main_loop_counter % 4000000 == 0)
        {
            mode_manager_update();
        }
        
        /* 멀티플렉싱을 위해 약 20ms마다 디스플레이 업데이트 */
        display_update_counter++;
        if (display_update_counter >= 800000)
        {
            display_update_counter = 0;
            
            mode_t current_mode = mode_manager_get_current_mode();
            
            if (current_mode == MODE_TIMER)
            {
                /* 타이머 모드에서 남은 시간 표시 */
                uint16_t remaining = timer_get_remaining();
                display_number(remaining);  /* 분 단위로 표시 */
            }
            else
            {
                /* 모드 번호 표시 (0-3) */
                display_mode((uint8_t)current_mode);
            }
        }
        
        /* 모드 3에서 타이머 만료 확인 */
        if (main_loop_counter % 1000000 == 0)
        {
            mode_t current_mode = mode_manager_get_current_mode();
            
            if (current_mode == MODE_TIMER && timer_is_expired())
            {
                buzzer_beep(500, 3);    /* 500ms 비프음, 3회 */
                LED_off();              /* LED 소등 */
                timer_clear_flag();
            }
        }
    }
    
    return 0;
}
