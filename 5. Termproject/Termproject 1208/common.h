#ifndef COMMON_H_
#define COMMON_H_

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

/* ============ 입출력 핀 정의 ============ */
#define PTC_CDS_SENSOR    15   /* 조도 센서 (ADC0_SE13) */
#define PTD_LED           16   /* 외부 보드 LED (FTM0_CH1) */
#define PTC_BUTTON        11   /* 버튼 (GPIO 입력) */
#define PTC_BUZZER        16   /* 부저 (GPIO 출력) */

/* ============ PWM 설정 상수 ============ */
#define PWM_MOD           8000  /* FTM0 카운터 최대값 (4ms 주기) */
#define PWM_DUTY_MAX      (PWM_MOD - 1)
#define PWM_DUTY_MIN      0

/* ============ ADC 채널 정의 ============ */
#define ADC_CDS_CHANNEL   13    /* CdS 조도 센서 */
#define ADC_POT_CHANNEL   12    /* 가변저항 (수동 모드) */

/* ============ 타이머 설정 ============ */
#define LPIT_TIMEOUT_1MS    80000    /* 1ms 주기 (80MHz 클록) */
#define LPIT_TIMEOUT_1SEC   40000000 /* 1초 주기 (40MHz SPLL2_DIV2) */

/* ============ 모드 열거형 ============ */
typedef enum {
    MODE_AUTO   = 0,   /* 자동 모드: CdS 센서 제어 */
    MODE_MANUAL = 1,   /* 수동 모드: 가변저항 제어 */
    MODE_CUSTOM = 2,   /* 사용자정의: 고정 밝기 */
    MODE_TIMER  = 3    /* 타이머 모드 */
} mode_t;

/* ============ 전역 변수 (main.c에서 선언) ============ */
extern volatile mode_t current_mode;
extern volatile int pwm_duty;
extern volatile uint32_t timer_counter;
extern volatile int mode_change_flag;

/* ============ 공통 함수 (초기화) ============ */
void PORT_init(void);               /* 포트 초기화 */
void WDOG_disable(void);            /* 워치독 비활성화 */
void FTM_init(void);                /* PWM 초기화 */
void ADC_init_channels(void);       /* ADC 초기화 */
void NVIC_init_IRQs(void);          /* 인터럽트 초기화 */
void LPIT0_init(void);              /* 타이머 초기화 */
void system_init(void);             /* 모든 시스템 초기화 한 번에 실행 */

/* ============ 공통 함수 (동작) ============ */
void FTM0_CH1_PWM(int duty);        /* PWM 듀티사이클 설정 */
uint16_t read_cds_sensor(void);     /* CdS 센서 값 읽기 */
uint16_t read_pot_sensor(void);     /* 가변저항 값 읽기 */

/* ============ 모드별 함수 ============ */
void do_mode_auto(void);            /* 모드 0: 자동 */
void do_mode_manual(void);          /* 모드 1: 수동 */
void do_mode_custom(void);          /* 모드 2: 사용자정의 */
void do_mode_timer(void);           /* 모드 3: 타이머 */

/* ============ 타이머 제어 함수 ============ */
void timer_start(uint32_t seconds); /* 타이머 시작 */
void timer_stop(void);              /* 타이머 중지 */
void timer_tick(void);              /* 타이머 카운트다운 (인터럽트 콜백) */
uint32_t timer_get_remaining(void); /* 남은 시간 조회 */
uint8_t timer_is_running(void);     /* 타이머 실행 중 여부 조회 */

/* ============ 7-SEGMENT LED 제어 함수 ============ */
void display_mode(uint8_t mode);                     /* 모드 번호 표시 */
void display_timer_countdown(uint32_t seconds);     /* 남은 시간 표시 */

/* ============ 헬퍼 함수 ============ */
int adc_to_pwm_duty(uint16_t adc_val);              /* ADC → PWM 듀티 변환 (선형) */
int adc_inverse_pwm(uint16_t adc_val);              /* ADC → PWM 듀티 변환 (역함수) */
void set_custom_brightness(int brightness);        /* 사용자정의 모드 밝기 설정 */

#endif /* COMMON_H_ */
