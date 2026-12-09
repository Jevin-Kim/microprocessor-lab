/*
 * 메인 프로그램: 스마트 LED 조명 제어 시스템
 * 
 * 4가지 동작 모드 구현:
 * - 모드 0: 자동 모드 (CdS 센서 기반 자동 조절)
 * - 모드 1: 수동 모드 (가변저항 기반 수동 조절)
 * - 모드 2: 사용자정의 모드 (고정 밝기)
 * - 모드 3: 타이머 모드 (카운트다운 후 소등)
 * 
 * 모드 선택: 푸시 버튼으로 전환 (인터럽트 처리)
 * 디스플레이: 7-SEGMENT LED로 현재 모드 표시
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"
#include "common.h"

/* ==================== 전역 변수 ==================== */

volatile uint8_t mode_select = 0;          /* 현재 동작 모드 (0-3) */
volatile uint8_t mode_changed = 0;         /* 모드 변경 플래그 */
volatile int pwm_duty = 0;                 /* 현재 PWM 듀티 (디버깅용) */
volatile uint32_t timer_counter = 0;       /* 타이머 카운터 (1초 주기) */

/* ==================== 7-SEGMENT LED 제어 함수 ==================== */

/*
 * 7-SEGMENT LED로 현재 모드 표시
 * 모드 0, 1, 2, 3을 숫자로 표시
 * 
 * 주의: 7-SEGMENT LED 핀 연결 정보 필요
 * (현재는 함수만 정의, 실제 구현은 보드 연결 후 작성)
 */
void display_mode(uint8_t mode)
{
    /* 7-SEGMENT LED 표시 (모드 번호 0, 1, 2, 3) */
    /* 
     * 예시 (보드 연결 필요):
     * PTB 또는 PTC 포트를 사용하여 7-SEGMENT 제어
     * - 모드 0: "0" 표시
     * - 모드 1: "1" 표시
     * - 모드 2: "2" 표시
     * - 모드 3: "3" 표시
     */
    // TODO: 보드의 7-SEGMENT LED 연결 정보에 따라 구현
}

void display_timer_countdown(uint32_t remaining_seconds)
{
    /* 7-SEGMENT LED로 남은 시간 표시 (분:초 형식)
     * 예: 300초 -> "05:00" 표시
     * 
     * 주의: 2개 디지트 7-SEGMENT LED 사용 시 "MM:SS" 형식 불가
     * 단일 디지트만 가능하면 분 단위로만 표시 (예: "5분" -> "5" 표시)
     */
    // TODO: 보드의 7-SEGMENT LED 연결 정보에 따라 구현
}

/* ==================== 버튼 인터럽트 처리 ==================== */

/*
 * 푸시 버튼 인터럽트 핸들러
 * 모드 변경 (0 → 1 → 2 → 3 → 0 → ...)
 * 
 * 주의: 실제 보드에서는 GPIO 인터럽트 설정 필요
 * (현재는 main 루프에서 버튼 상태 모의)
 */
void button_interrupt_handler(void)
{
    /* 모드 순환 (0 → 1 → 2 → 3 → 0) */
    mode_select = (mode_select + 1) % 4;
    mode_changed = 1;
    
    /* 7-SEGMENT LED로 현재 모드 표시 */
    display_mode(mode_select);
}

/* ==================== 타이머 인터럽트 핸들러 ==================== */

void LPIT0_Ch0_IRQHandler(void)
{
    /* LPIT0 타이머 플래그 클리어 */
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
    
    /* 타이머 카운터 증가 (1초마다 호출) */
    timer_counter++;
    
    /* 모드 3 (타이머 모드)에서만 카운트다운 */
    if (mode_select == 3)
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
    display_mode(mode_select);
    
    /* 3. 무한 루프 */
    for (;;)
    {
        /* 모드 변경 처리 */
        if (mode_changed)
        {
            mode_changed = 0;
            
            /* 모드 전환 시 LED OFF */
            FTM0_CH1_PWM(0);
            
            /* 타이머 모드 종료 시 타이머 중지 */
            if (mode_select != 3)
            {
                timer_stop();
            }
        }
        
        /* 각 모드별 동작 처리 */
        switch (mode_select)
        {
            case 0:  /* 모드 0: 자동 모드 */
                do_mode_auto();
                break;
                
            case 1:  /* 모드 1: 수동 모드 */
                do_mode_manual();
                break;
                
            case 2:  /* 모드 2: 사용자정의 모드 */
                do_mode_custom();
                break;
                
            case 3:  /* 모드 3: 타이머 모드 */
                do_mode_timer();
                break;
                
            default:
                /* 에러: 유효하지 않은 모드 */
                mode_select = 0;
                break;
        }
    }
    
    return 0;
}

/* ==================== 모드 함수 인클루드 ==================== */

/*
 * 각 모드 구현을 별도 파일에서 include
 * 주의: 프로젝트 빌드 시 이 주석을 활성화하고,
 *      Keil µVision에서 각 모드 파일을 프로젝트에 추가하거나
 *      아래 주석을 해제하여 직접 include 가능
 * 
 * 방법 1: Keil µVision 프로젝트에 파일 추가
 * - mode_auto.c
 * - mode_manual.c
 * - mode_custom.c
 * - mode_timer.c
 * - init.c
 * 를 프로젝트 소스 파일에 추가
 * 
 * 방법 2: main.c에 직접 include (권장하지 않음)
 * #include "mode_auto.c"
 * #include "mode_manual.c"
 * #include "mode_custom.c"
 * #include "mode_timer.c"
 * #include "init.c"
 */
