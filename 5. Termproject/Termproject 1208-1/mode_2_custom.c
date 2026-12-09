/*
 * 모드 2: 사용자정의 모드 (고정 밝기)
 * LED를 일정한 밝기로 유지
 * 
 * 사용된 실습 코드:
 * - ex8-0: PWM 출력 제어
 * 
 * 개선: 모드 전환만 가능하도록 설정
 * 사용자가 나중에 색상 변환, 깜빡임 등의 기능을 추가 구현할 수 있음
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

/* ============ 입출력 핀 정의 ============ */
#define PTD_LED           16   /* 외부 보드 LED (FTM0_CH1) */

/* ============ PWM 설정 상수 ============ */
#define PWM_MOD           8000  /* FTM0 카운터 최대값 (1ms 주기) */
#define PWM_DUTY_MAX      (PWM_MOD - 1)  /* 7999 */
#define PWM_DUTY_MIN      0

/* ============ 고정 밝기 설정 ============ */
#define CUSTOM_BRIGHTNESS 4000  /* 고정 밝기 (0-7999, 기본값 50%) */

/* ============ 디버깅용 전역 변수 ============ */
volatile int pwm_duty = 0;

/* ==================== 모드 2: 사용자정의 모드 ==================== */
/*
 * 동작:
 * 1. 고정된 PWM 듀티값 설정 (밝기 조절 가능)
 * 2. 센서 입력 무시
 * 3. LED를 일정 밝기로 유지
 * 
 * 확장 기능 (사용자 추가 구현):
 * - 색상 변환 (RGB LED 사용 시)
 * - 깜빡임 (PWM 듀티 변조)
 * - 호흡 효과 (밝기 증감)
 * - 타이머와 조합 등
 */

void do_mode_custom(void)
{
    /* 1. 고정된 밝기 값으로 LED 설정 */
    FTM0_CH1_PWM(CUSTOM_BRIGHTNESS);
    
    /* 2. 디버깅용 플래그 설정 */
    pwm_duty = CUSTOM_BRIGHTNESS;
    
    /* TODO: 사용자가 추가 기능을 여기에 구현
     * 예시:
     * - 가변저항으로 밝기 조절
     * - 버튼으로 효과 선택 (깜빡임, 호흡 등)
     * - 타이머와 조합하여 자동 종료
     */
}

/* ==================== PWM 출력 함수 ==================== */

/*
 * PWM 듀티사이클 설정 함수
 */
void FTM0_CH1_PWM(int duty)
{
    /* 1. 범위 체크 */
    if (duty < 0)
        duty = 0;
    if (duty > PWM_DUTY_MAX)
        duty = PWM_DUTY_MAX;
    
    /* 2. FTM0 채널 1의 비교값(CnV) 설정 */
    FTM0->CONTROLS[1].CnV = duty;
    
    /* 3. FTM0 카운터 시작 (클록 소스 활성화) */
    FTM0->SC |= FTM_SC_CLKS(3);
}

/* ==================== 밝기 조절 함수 ==================== */

/*
 * 사용자정의 밝기 설정 함수
 * @param brightness: 밝기 값 (0-7999)
 */
void set_custom_brightness(int brightness)
{
    if (brightness < 0)
        brightness = 0;
    if (brightness > PWM_DUTY_MAX)
        brightness = PWM_DUTY_MAX;
    
    FTM0_CH1_PWM(brightness);
    pwm_duty = brightness;
}
