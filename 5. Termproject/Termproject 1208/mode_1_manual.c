/*
 * 모드 1: 수동 모드 (가변저항 기반 조명 제어)
 * 사용자가 가변저항을 조정하여 LED 밝기를 직접 제어
 * 
 * 사용된 실습 코드:
 * - ex8-3: ADC 센서 값 읽기
 * - ex8-0: PWM 출력 제어
 */

#include "common.h"

/* ==================== 모드 1: 수동 모드 ==================== */
/*
 * 동작:
 * 1. 가변저항(ADC 채널 12)에서 사용자 입력 값 읽기
 * 2. ADC 값을 선형으로 PWM 듀티로 변환
 * 3. LED 밝기 적용
 * 
 * 센서 특성:
 * - 가변저항 ↓: ADC 값 ↓ → PWM 듀티 ↓ → LED 어두워짐
 * - 가변저항 ↑: ADC 값 ↑ → PWM 듀티 ↑ → LED 밝아짐
 */

void do_mode_manual(void)
{
    /* 1. 가변저항 값 읽기 (0-4095, 12비트 ADC) */
    uint16_t adc_value = read_pot_sensor();
    
    /* 2. ADC 값을 PWM 듀티로 변환 (선형, 정방향)
     * 가변저항 조정에 직접 반응 */
    int duty = adc_to_pwm_duty(adc_value);
    
    /* 3. LED 밝기 적용 */
    FTM0_CH1_PWM(duty);
    
    /* 4. 디버깅용 플래그 설정 (필요시) */
    pwm_duty = duty;
}
