/*
 * 모드 0: 자동 모드 (CdS 센서 기반 조명 제어)
 * 주변이 밝으면 조명 어두워짐 (역함수 적용)
 * 
 * 사용된 실습 코드:
 * - ex8-3: ADC 센서 값 읽기
 * - ex8-0: PWM 출력 제어
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

/* ============ 입출력 핀 정의 ============ */
#define PTC_CDS_SENSOR    15   /* 조도 센서 (ADC0_SE13) */
#define PTD_LED           16   /* 외부 보드 LED (FTM0_CH1) */

/* ============ PWM 설정 상수 ============ */
#define PWM_MOD           8000  /* FTM0 카운터 최대값 (1ms 주기) */
#define PWM_DUTY_MAX      (PWM_MOD - 1)  /* 7999 */
#define PWM_DUTY_MIN      0

/* ============ ADC 채널 정의 ============ */
#define ADC_CDS_CHANNEL   13    /* CdS 조도 센서 */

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

/* ============ 디버깅용 전역 변수 ============ */
volatile int pwm_duty = 0;

/* ============ 포트 및 PWM 초기화 ============ */

/*
 * PORTD 초기화 (LED 출력용)
 * PTD16: LED 핀 (FTM0_CH1 PWM 출력)
 */
void PORT_init_mode0(void)
{
    /* PORTD 클록 활성화 */
    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PTD16을 FTM0_CH1 (멀티플렉스 함수 2)으로 설정 */
    PORTD->PCR[PTD_LED] |= PORT_PCR_MUX(2);
}

/*
 * FTM0 PWM 초기화
 * - 채널: CH1 (PTD16)
 * - 모드: 엣지 정렬 PWM, LOW 활성
 * - 주기: 1ms (8MHz 클록, MOD=8000)
 */
void FTM_init_mode0(void)
{
    /* FTM0 클록 설정 */
    PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;    /* 설정 전에 클록 비활성화 */
    PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010)    /* 클록 소스: 8MHz SIRCDIV1_CLK */
                                | PCC_PCCn_CGC_MASK;    /* FTM0 클록 활성화 */
    
    /* FTM0 카운터 모드 설정 */
    FTM0->SC = FTM_SC_PWMEN1_MASK      /* CH1 PWM 출력 활성화 */
             | FTM_SC_PS(0);           /* 프리스케일러 = 1 */
    
    /* FTM0 카운터 범위 설정 (PWM 주기) */
    FTM0->MOD = PWM_MOD - 1;           /* 카운터 최대값 = 7999 (1ms 주기) */
    FTM0->CNTIN = FTM_CNTIN_INIT(0);   /* 카운터 초기값 = 0 */
    
    /* FTM0 CH1 PWM 모드 설정 */
    FTM0->CONTROLS[1].CnSC |= FTM_CnSC_MSB_MASK;   /* 모드 선택 */
    FTM0->CONTROLS[1].CnSC |= FTM_CnSC_ELSA_MASK;  /* 엣지 정렬 PWM, LOW 활성 */
}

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

/* ==================== PWM 출력 함수 ==================== */

/*
 * PWM 듀티사이클 설정 함수
 * 
 * 목적:
 *   LED의 밝기를 제어 (0: OFF ~ 7999: 최대 밝기)
 * 
 * 듀티사이클 설명:
 *   - duty = 0     → 0% 듀티   → LED OFF
 *   - duty = 4000  → 50% 듀티  → LED 중간 밝기
 *   - duty = 7999  → 100% 듀티 → LED 최대 밝기
 */
void FTM0_CH1_PWM(int duty)
{
    /* 1. 범위 체크 */
    if (duty < 0)
        duty = 0;
    if (duty > PWM_DUTY_MAX)
        duty = PWM_DUTY_MAX;
    
    /* 2. FTM0 채널 1의 비교값(CnV) 설정
     * PWM 작동 원리:
     * - 카운터가 0부터 MOD(8000)까지 증가
     * - CnV 값까지는 출력이 HIGH
     * - CnV 값 이후는 출력이 LOW */
    FTM0->CONTROLS[1].CnV = duty;
    
    /* 3. FTM0 카운터 시작 (클록 소스 활성화) */
    FTM0->SC |= FTM_SC_CLKS(3);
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
 * 채널: ADC 채널 12 (PORTC14)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_pot_sensor(void)
{
    convertAdcChan(ADC_POT_CHANNEL);  /* 채널 12 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}
