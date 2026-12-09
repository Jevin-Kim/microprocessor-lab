/*
 * 모드 3: 타이머 모드 (카운트다운 후 소등)
 * 설정된 시간 후 자동으로 LED 소등
 * 
 * 사용된 실습 코드:
 * - ex8-0: LPIT0 타이머 인터럽트
 * - PWM 출력 제어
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

/* ============ 타이머 설정 ============ */
#define LPIT_TIMEOUT_1SEC   40000000 /* 1초 주기 (40MHz SPLL2_DIV2) */

/* ==================== 모드 3: 타이머 모드 ==================== */
/*
 * 동작:
 * 1. 사용자가 타이머 시간 설정 (예: 5분)
 * 2. LPIT0 1초 주기 인터럽트로 카운트다운
 * 3. 시간 경과 후 LED 소등 및 부저 울림
 * 
 * 타이머 설정 (1초 주기):
 * - LPIT_TIMEOUT = 40000000 (40MHz SPLL2_DIV2)
 */

volatile uint32_t timer_remaining = 0;    /* 남은 시간 (분 단위) */
volatile uint8_t timer_expired = 0;       /* 타이머 만료 플래그 */
volatile uint8_t timer_running = 0;       /* 타이머 실행 중 플래그 */
volatile uint8_t timer_enabled = 0;       /* 타이머 활성화 플래그 */
volatile uint8_t timer_setting_mode = 0;  /* 타이머 설정 모드 플래그 */
static uint8_t second_counter = 0;        /* 1분 카운팅을 위한 초 카운터 (0-59) */

void do_mode_timer(void)
{
    /* 1. 타이머 설정 모드: 가변저항으로 시간 설정 */
    if (timer_setting_mode)
    {
        /* 가변저항으로 타이머 시간 설정 (0-60분) */
        uint16_t pot_value = read_pot_sensor();
        
        /* ADC 값을 분 단위로 변환 (0~60분) */
        uint32_t minutes = (pot_value * 60) / 4095;
        
        /* 최대 60분 제한 */
        if (minutes > 60)
            minutes = 60;
        
        timer_remaining = minutes;
        
        /* 7-SEGMENT LED에 설정값 표시 */
        display_timer_countdown(minutes);
        
        return;
    }
    
    /* 2. 타이머 실행 모드 */
    if (!timer_enabled && !timer_running)
    {
        /* 타이머가 비활성화되면 LED OFF */
        FTM0_CH1_PWM(0);
        return;
    }
    
    /* 3. 타이머 만료 체크 */
    if (timer_expired)
    {
        FTM0_CH1_PWM(0);  /* LED OFF */
        timer_expired = 0;
        timer_running = 0;
        timer_enabled = 0;
        
        /* 부저 울림 */
        buzzer_beep();
    }
}

/*
 * 타이머 시작 함수
 * @param minutes: 카운트다운 시간 (분 단위)
 */
void timer_start(uint32_t minutes)
{
    if (minutes > 60)
        minutes = 60;  /* 최대 60분 제한 */
    
    timer_remaining = minutes;
    timer_expired = 0;
    timer_running = 1;
    timer_enabled = 1;
    second_counter = 0;
    timer_setting_mode = 0;  /* 설정 모드 종료, 실행 모드로 */
    
    /* LED를 기본 밝기로 켜기 */
    FTM0_CH1_PWM(4000);  /* 50% 밝기 */
}

/*
 * 타이머 중지 함수
 */
void timer_stop(void)
{
    timer_running = 0;
    timer_enabled = 0;
    timer_remaining = 0;
    second_counter = 0;
    FTM0_CH1_PWM(0);  /* LED OFF */
}

/*
 * 타이머 인터럽트 핸들러 콜백
 * LPIT0_Ch0_IRQHandler()에서 호출됨 (1초마다)
 * 
 * 개선: 1초 주기를 60초씩 모아서 1분 단위 카운트다운
 */
void timer_tick(void)
{
    if (timer_running && timer_remaining > 0)
    {
        second_counter++;  /* 1초 증가 */
        
        /* 60초마다 1분 감소 */
        if (second_counter >= 60)
        {
            timer_remaining--;  /* 1분 감소 */
            second_counter = 0;  /* 초 카운터 초기화 */
            
            /* 7-SEGMENT LED 업데이트 */
            display_timer_countdown(timer_remaining);
            
            if (timer_remaining == 0)
            {
                timer_expired = 1;
            }
        }
    }
}

/*
 * 남은 시간 조회 함수
 * @return: 남은 시간 (분)
 */
uint32_t timer_get_remaining(void)
{
    return timer_remaining;
}

/*
 * 타이머 상태 조회 함수
 * @return: 1 (실행 중), 0 (중지)
 */
uint8_t timer_is_running(void)
{
    return timer_running;
}

/* ==================== 센서 읽기 함수 ==================== */

#define ADC_POT_CHANNEL   12    /* 가변저항 (타이머 시간 설정) */
#define ADC_CDS_CHANNEL   13    /* CdS 센서 (사용 안 함) */

/*
 * 가변저항 값 읽기 (타이머 시간 설정용)
 * 채널: ADC 채널 12 (PORTC14)
 * 반환: 0-4095 (12비트 ADC 값)
 */
uint16_t read_pot_sensor(void)
{
    convertAdcChan(ADC_POT_CHANNEL);  /* 채널 12 선택 */
    while (adc_complete() == 0) {}     /* ADC 변환 완료 대기 */
    return read_adc_chx();             /* 결과 반환 */
}

/* ==================== 부저 제어 함수 ==================== */

/*
 * 부저 울림 (알람 신호)
 * 
 * 주의: 부저 핀 연결 정보 필요
 * 현재는 함수만 정의, 실제 구현은 보드 연결 후 작성
 * 
 * 예시 (PTB3에 부저 연결된 경우):
 * - 부저 울림: PTB3 = 1 (HIGH)
 * - 부저 끔: PTB3 = 0 (LOW)
 * - 패턴: 100ms ON, 100ms OFF, 반복
 */
void buzzer_beep(void)
{
    /* 부저 울림 (500ms 동안 울림)
     * TODO: 보드의 부저 핀 연결 정보에 따라 구현
     * 
     * 예시 코드:
     * PTB->PSOR |= (1 << 3);  // PTB3 = HIGH (부저 ON)
     * DelayMs(500);
     * PTB->PCOR |= (1 << 3);  // PTB3 = LOW (부저 OFF)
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
