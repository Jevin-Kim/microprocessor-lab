/*
 * 메인 프로그램: 스마트 LED 조명 제어 시스템
 * 
 * 4가지 동작 모드 구현:
 * - 모드 0: 자동 모드 (CdS 센서 기반 자동 조절)
 * - 모드 1: 수동 모드 (가변저항 기반 수동 조절)
 * - 모드 2: 사용자정의 모드 (고정 밝기 - 사용자가 추가 기능 구현)
 * - 모드 3: 타이머 모드 (카운트다운 후 소등)
 * 
 * 모드 선택: 푸시 버튼으로 전환 (인터럽트 처리)
 * 디스플레이: 7-SEGMENT LED로 현재 모드 표시 및 타이머 카운트다운 표시
 * 알람: 타이머 종료 시 부저 울림
 * 
 * 개선 사항:
 * 1. 타이머가 1분 단위로 감소 (1초 단위 → 1분 단위)
 * 2. 타이머 중 모드 0·1의 조명 계속 동작 (병렬 처리)
 * 3. 가변저항으로 타이머 시간 설정 (0-60분)
 * 4. 7-SEGMENT LED로 모드 및 타이머 표시
 * 5. 버튼으로 모드 선택 및 타이머 활성화
 * 6. 타이머 종료 시 부저 알람
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

/* ==================== 함수 프로토타입 선언 ==================== */

/* 모드 함수 */
void do_mode_auto(void);       /* 모드 0: 자동 모드 */
void do_mode_manual(void);     /* 모드 1: 수동 모드 */
void do_mode_custom(void);     /* 모드 2: 사용자정의 모드 */
void do_mode_timer(void);      /* 모드 3: 타이머 모드 */

/* 초기화 함수 */
void system_init(void);        /* 시스템 전체 초기화 */
void PORT_init_mode0(void);    /* 포트 초기화 (모드 0) */
void FTM_init_mode0(void);     /* PWM 초기화 (모드 0) */

/* PWM 제어 함수 */
void FTM0_CH1_PWM(int duty);   /* PWM 듀티 설정 */

/* 타이머 함수 */
void timer_start(uint32_t minutes);  /* 타이머 시작 (분 단위) */
void timer_stop(void);               /* 타이머 중지 */
void timer_tick(void);               /* 타이머 카운트다운 (1초마다 호출) */
uint32_t timer_get_remaining(void);  /* 남은 시간 조회 (분) */
uint8_t timer_is_running(void);      /* 타이머 상태 조회 */

/* 7-SEGMENT LED 제어 함수 */
void display_mode(uint8_t mode);                        /* 현재 모드 표시 */
void display_timer_countdown(uint32_t remaining_time);  /* 타이머 표시 */

/* 부저 제어 함수 */
void buzzer_beep(void);  /* 부저 울림 (타이머 종료 알람) */

/* ==================== 전역 변수 ==================== */

volatile uint8_t mode_select = 0;                /* 현재 동작 모드 (0-3) */
volatile uint8_t light_mode = 0;                 /* 현재 조명 모드 (0, 1, 2) */
volatile uint8_t timer_enabled = 0;              /* 타이머 활성화 플래그 */
volatile uint8_t timer_setting_mode = 0;         /* 타이머 설정 모드 플래그 */
volatile uint8_t mode_changed = 0;               /* 모드 변경 플래그 */
volatile int pwm_duty = 0;                       /* 현재 PWM 듀티 (디버깅용) */
volatile uint32_t timer_counter = 0;             /* 타이머 카운터 (1초 주기) */
volatile uint8_t button_pressed = 0;             /* 버튼 눌림 플래그 */

extern volatile uint32_t timer_remaining;        /* mode_3_timer.c 전역 변수 */
extern volatile uint8_t timer_expired;           /* mode_3_timer.c 전역 변수 */
extern volatile uint8_t timer_running;           /* mode_3_timer.c 전역 변수 */

/* ==================== 7-SEGMENT LED 제어 함수 ==================== */

/*
 * 7-SEGMENT LED로 현재 모드 표시
 * 모드 0, 1, 2, 3을 숫자로 표시
 * 
 * 주의: 7-SEGMENT LED 핀 연결 정보 필요
 * (현재는 함수만 정의, 실제 구현은 보드 연결 후 작성)
 * 
 * 개선: 모드 표시 및 타이머 카운트다운 모두 지원
 */
void display_mode(uint8_t mode)
{
    /* 7-SEGMENT LED 표시 (모드 번호 0, 1, 2, 3) */
    /* 
     * TODO: 보드의 7-SEGMENT LED 연결 정보에 따라 구현
     * 예시:
     * - 모드 0: "0" 표시
     * - 모드 1: "1" 표시
     * - 모드 2: "2" 표시
     * - 모드 3: "3" 표시
     */
}

void display_timer_countdown(uint32_t remaining_time)
{
    /* 7-SEGMENT LED로 남은 시간 표시
     * 
     * 타이머 설정 단계: 분 단위로 표시 (예: "05" = 5분)
     * 타이머 실행 단계: 분:초 형식 또는 분 단위만 표시
     * 
     * TODO: 보드의 7-SEGMENT LED 연결 정보에 따라 구현
     * 2자리 디지트 7-SEGMENT LED 사용 시:
     *   - "MM" 형식으로 분만 표시 (추천)
     *   - 또는 "MM:SS" 형식으로 분:초 표시 (4자리 필요)
     */
}

/* ==================== 버튼 인터럽트 처리 ==================== */

/*
 * 푸시 버튼 인터럽트 핸들러
 * 
 * 단순 클릭: 모드 변경 (0 → 1 → 2 → 3 → 0 → ...)
 * 
 * 주의: 실제 보드에서는 GPIO 인터럽트 설정 필요
 * (현재는 main 루프에서 버튼 상태 모의)
 */
void button_interrupt_handler(void)
{
    /* 모드 순환 (0 → 1 → 2 → 3 → 0) */
    if (timer_setting_mode)
    {
        /* 타이머 설정 중이면: 버튼 클릭 → 타이머 시작 */
        timer_start(timer_remaining);  /* 현재 설정값으로 타이머 시작 */
        timer_setting_mode = 0;
    }
    else
    {
        /* 일반 모드: 버튼 클릭 → 모드 변경 */
        mode_select = (mode_select + 1) % 4;
        
        /* 모드 3 선택 시 타이머 설정 모드 활성화 */
        if (mode_select == 3)
        {
            timer_setting_mode = 1;
            timer_enabled = 0;
        }
        else
        {
            timer_setting_mode = 0;
            timer_enabled = 0;
            timer_stop();
        }
    }
    
    /* 7-SEGMENT LED로 현재 모드 표시 */
    display_mode(mode_select);
    
    button_pressed = 0;  /* 버튼 처리 완료 */
}

/* ==================== 타이머 인터럽트 핸들러 ==================== */

void LPIT0_Ch0_IRQHandler(void)
{
    /* LPIT0 타이머 플래그 클리어 */
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
    
    /* 타이머 카운터 증가 (1초마다 호출) */
    timer_counter++;
    
    /* 모드 3 (타이머 모드)에서만 카운트다운 */
    if (mode_select == 3 && timer_running)
    {
        timer_tick();  /* 타이머 카운트다운 처리 */
    }
}

/* ==================== 메인 루프 ==================== */

int main(void)
{
    /* 1. 시스템 초기화 */
    system_init();
    
    /* 2. 초기 모드 설정 */
    mode_select = 0;
    light_mode = 0;
    display_mode(mode_select);
    
    /* 3. 무한 루프 */
    for (;;)
    {
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        /* 1단계: 조명 모드 (항상 실행 - 타이머와 병렬) */
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        
        switch (light_mode)
        {
            case 0:  /* 모드 0: 자동 모드 (CdS 센서) */
                do_mode_auto();
                break;
                
            case 1:  /* 모드 1: 수동 모드 (가변저항) */
                do_mode_manual();
                break;
                
            case 2:  /* 모드 2: 사용자정의 모드 */
                do_mode_custom();
                break;
                
            default:
                light_mode = 0;
                break;
        }
        
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        /* 2단계: 모드 3 (타이머 모드) */
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        
        if (mode_select == 3)
        {
            do_mode_timer();
        }
        
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        /* 3단계: 버튼 처리 (모드 변경) */
        /* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
        
        if (button_pressed)
        {
            button_interrupt_handler();
            
            /* 모드 전환 시 조명 초기화 */
            if (mode_select != 3)
            {
                light_mode = mode_select;
            }
        }
    }
    
    return 0;
}

/* ==================== 모드 함수 인클루드 ==================== */

/*
 * 각 모드 구현을 별도 파일에서 include
 * 
 * 방법: Keil µVision 프로젝트에 다음 파일 추가
 * - mode_0_auto.c
 * - mode_1_manual.c
 * - mode_2_custom.c
 * - mode_3_timer.c
 * - init.c
 */
