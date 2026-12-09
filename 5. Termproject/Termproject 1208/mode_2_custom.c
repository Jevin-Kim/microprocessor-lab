/*
 * 모드 2: 사용자정의 모드 (고정 밝기)
 * LED를 일정한 밝기로 유지
 * 
 * 사용된 실습 코드:
 * - ex8-0: PWM 출력 제어
 */

#include "common.h"

/* ==================== 모드 2: 사용자정의 모드 ==================== */
/*
 * 동작:
 * 1. 고정된 PWM 듀티값 설정 (밝기 조절 가능)
 * 2. 센서 입력 무시
 * 3. LED를 일정 밝기로 유지
 */

#define CUSTOM_BRIGHTNESS 4000  /* 고정 밝기 (0-7999, 기본값 50%) */

void do_mode_custom(void)
{
    /* 1. 고정된 밝기 값으로 LED 설정 */
    FTM0_CH1_PWM(CUSTOM_BRIGHTNESS);
    
    /* 2. 디버깅용 플래그 설정 */
    pwm_duty = CUSTOM_BRIGHTNESS;
}

/* 필요시 나중에 버튼이나 다른 인터페이스로 밝기 조절 가능 */
void set_custom_brightness(int brightness)
{
    if (brightness < 0)
        brightness = 0;
    if (brightness > PWM_DUTY_MAX)
        brightness = PWM_DUTY_MAX;
    
    FTM0_CH1_PWM(brightness);
    pwm_duty = brightness;
}
