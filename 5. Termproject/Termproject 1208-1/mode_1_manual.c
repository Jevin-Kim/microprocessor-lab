/*
 * 모드 1: 수동 모드 (가변저항 기반 조명 제어)
 * 사용자가 가변저항을 조정하여 LED 밝기를 직접 제어
 * 
 * 사용된 실습 코드:
 * - ex8-3: ADC 센서 값 읽기
 * - ex8-0: PWM 출력 제어
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

/* ============ 입출력 핀 정의 ============ */
#define PTC_POT_SENSOR    14   /* 가변저항 (ADC0_SE12) */
#define PTD_LED           16   /* 외부 보드 LED (FTM0_CH1) */

/* ============ PWM 설정 상수 ============ */
#define PWM_MOD           8000  /* FTM0 카운터 최대값 (1ms 주기) */
#define PWM_DUTY_MAX      (PWM_MOD - 1)  /* 7999 */
#define PWM_DUTY_MIN      0

/* ============ ADC 채널 정의 ============ */
#define ADC_POT_CHANNEL   12    /* 가변저항 (수동 모드) */

/* ============ 디버깅용 전역 변수 ============ */
volatile int pwm_duty = 0;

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

/* ==================== ADC-PWM 변환 함수 ==================== */

/*
 * ADC 값을 PWM 듀티로 선형 변환 (정방향)
 * 
 * 목적:
 *   가변저항에서 읽은 ADC 값을 그대로 LED 밝기로 변환
 * 
 * 입력:  adc_val (0-4095, 12비트 ADC)
 * 출력:  duty (0-7999, PWM 듀티)
 * 
 * 공식: duty = (adc_val / 4095) × 7999
 */
int adc_to_pwm_duty(uint16_t adc_val)
{
    if (adc_val > 4095)
        adc_val = 4095;
    
    return (int)((adc_val * PWM_DUTY_MAX) / 4095);
}

/* ==================== 센서 읽기 함수 ==================== */

/*
 * 가변저항 값 읽기
 * 채널: ADC 채널 12 (PORTC14)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_pot_sensor(void)
{
    convertAdcChan(ADC_POT_CHANNEL);  /* 채널 12 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}

/*
 * CdS 센서 값 읽기 (모드 0에서 사용)
 * 채널: ADC 채널 13 (PORTC15)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_cds_sensor(void)
{
    convertAdcChan(ADC_CDS_CHANNEL);  /* 채널 13 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}

#define ADC_CDS_CHANNEL   13    /* CdS 센서 (모드 0에서 사용) */
