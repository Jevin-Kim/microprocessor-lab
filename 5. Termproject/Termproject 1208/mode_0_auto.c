/*
 * 모드 0: 자동 모드 (CdS 센서 기반 조명 제어)
 * 주변이 밝으면 조명 어두워짐 (역함수 적용)
 * 
 * 사용된 실습 코드:
 * - ex8-3: ADC 센서 값 읽기
 * - ex8-0: PWM 출력 제어
 */

#include "common.h"

/* ==================== 모드 0: 자동 모드 ==================== */
/*
 * 동작:
 * 1. CdS 센서(ADC 채널 13)에서 주변 조도 값 읽기
 * 2. ADC 값을 선형으로 PWM 듀티로 변환
 * 3. LED 밝기 적용
 * 
 * 센서 특성:
 * - 주변이 밝음: ADC 값 ↑ → PWM 듀티 ↑ → LED 어두워짐
 * - 주변이 어두움: ADC 값 ↓ → PWM 듀티 ↓ → LED 밝아짐
 */

void do_mode_auto(void)
{
    /* 1. CdS 센서 값 읽기 (0-4095, 12비트 ADC) */
    uint16_t adc_value = read_cds_sensor();
    
    /* 2. ADC 값을 PWM 듀티로 변환 (역함수 적용)
     * 밝음 → LED 어두워짐, 어두움 → LED 밝아짐 */
    int duty = adc_inverse_pwm(adc_value);
    
    /* 3. LED 밝기 적용 */
    FTM0_CH1_PWM(duty);
    
    /* 4. 디버깅용 플래그 설정 (필요시) */
    pwm_duty = duty;
}

/* ==================== 헬퍼 함수 ==================== */

/*
 * ADC 값을 PWM 듀티로 선형 변환 (정방향)
 * 
 * 입력:  adc_val (0-4095, 12비트 ADC 값)
 * 출력:  duty (0-7999, PWM 듀티)
 * 
 * 공식: duty = (adc_val / 4095) × 7999
 */
uint16_t adc_to_pwm_duty(uint16_t adc_val)
{
    if (adc_val > 4095)
        adc_val = 4095;
    
    return (uint16_t)((adc_val * PWM_DUTY_MAX) / 4095);
}

/*
 * ADC 값을 PWM 듀티로 역함수 변환
 * 
 * 입력:  adc_val (0-4095, CdS 센서 값)
 * 출력:  duty (0-7999, PWM 듀티)
 * 
 * 공식: duty = PWM_MAX - (adc_val / 4095) × PWM_MAX
 *       → 센서 값 ↑ 이면 듀티 ↓ (LED 어두워짐)
 *       → 센서 값 ↓ 이면 듀티 ↑ (LED 밝아짐)
 */
uint16_t adc_inverse_pwm(uint16_t adc_val)
{
    if (adc_val > 4095)
        adc_val = 4095;
    
    uint16_t linear_duty = adc_to_pwm_duty(adc_val);
    return PWM_DUTY_MAX - linear_duty;
}

/* ==================== 센서 읽기 함수 ==================== */

/*
 * CdS 센서 값 읽기
 * 채널: ADC 채널 13 (PORTC15)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_cds_sensor(void)
{
    convertAdcChan(ADC_CDS_CHANNEL);  /* 채널 13 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}

/*
 * 가변저항 값 읽기 (모드 1에서 사용)
 * 채널: ADC 채널 12 (PORTB12)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_pot_sensor(void)
{
    convertAdcChan(ADC_POT_CHANNEL);  /* 채널 12 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}
