/*
 * 모드 3: 타이머 모드 (카운트다운 후 소등)
 * 설정된 시간 후 자동으로 LED 소등
 * 
 * 사용된 실습 코드:
 * - ex8-0: LPIT0 타이머 인터럽트
 * - PWM 출력 제어
 */

#include "common.h"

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

volatile uint32_t timer_remaining = 0;    /* 남은 시간 (초 단위) */
volatile uint8_t timer_expired = 0;       /* 타이머 만료 플래그 */
volatile uint8_t timer_running = 0;       /* 타이머 실행 중 플래그 */

void do_mode_timer(void)
{
    /* 1. 타이머 카운트다운 처리
     * timer_counter는 LPIT0 인터럽트에서 증가 */
    
    if (!timer_running)
    {
        /* 타이머가 실행 중이지 않으면 리턴 */
        FTM0_CH1_PWM(0);  /* LED OFF */
        return;
    }
    
    /* 2. 타이머 만료 체크 */
    if (timer_expired)
    {
        FTM0_CH1_PWM(0);  /* LED OFF */
        timer_expired = 0;
        timer_running = 0;
        
        /* 부저 울림 (필요시 추가) */
        // buzzer_beep();
    }
    else
    {
        /* 3. 타이머가 진행 중이면 현재 밝기 유지 */
        // LED는 이미 켜져 있음 (다른 모드에서 설정된 밝기 유지)
    }
}

/*
 * 타이머 시작 함수
 * @param seconds: 카운트다운 시간 (초)
 */
void timer_start(uint32_t seconds)
{
    timer_remaining = seconds;
    timer_expired = 0;
    timer_running = 1;
    
    /* LED를 현재 모드의 기본 밝기로 켜기 */
    FTM0_CH1_PWM(4000);  /* 기본값 50% 밝기 */
}

/*
 * 타이머 중지 함수
 */
void timer_stop(void)
{
    timer_running = 0;
    timer_remaining = 0;
    FTM0_CH1_PWM(0);  /* LED OFF */
}

/*
 * 타이머 인터럽트 핸들러 콜백
 * LPIT0_Ch0_IRQHandler()에서 호출됨 (1초마다)
 */
void timer_tick(void)
{
    if (timer_running && timer_remaining > 0)
    {
        timer_remaining--;
        
        if (timer_remaining == 0)
        {
            timer_expired = 1;
        }
    }
}

/*
 * 남은 시간 조회 함수
 * @return: 남은 시간 (초)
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
