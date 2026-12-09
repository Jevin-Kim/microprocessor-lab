/*
 * 타이머 제어 구현
 * 모드 3 (타이머 모드)을 위한 카운트다운 타이머에 LPIT 채널 1 사용
 */

#include "timer_control.h"

typedef struct {
    timer_state_t state;
    uint32_t total_seconds;      /* Total countdown time in seconds */
    uint32_t remaining_seconds;  /* Remaining time */
    uint8_t expired_flag;        /* Timer expired flag */
} timer_state_data_t;

static timer_state_data_t timer_state = {
    .state = TIMER_STOPPED,
    .total_seconds = 0,
    .remaining_seconds = 0,
    .expired_flag = 0
};

void timer_init(void)
{
    /* LPIT 클록 활성화 */
    PCC->PCCn[TIMER_MOD_INDEX] &= ~PCC_PCCn_CGC_MASK;
    PCC->PCCn[TIMER_MOD_INDEX] |= PCC_PCCn_PCS(6);  /* 클록 소스: SPLL2_DIV2_CLK */
    PCC->PCCn[TIMER_MOD_INDEX] |= PCC_PCCn_CGC_MASK;  /* 클록 활성화 */
    
    /* LPIT 모듈 설정 */
    TIMER_MOD->MCR = 0;
    TIMER_MOD->MCR |= LPIT_MCR_M_CEN_MASK;  /* LPIT 모듈 클록 활성화 */
    
    /* LPIT 채널 1 설정 */
    TIMER_MOD->MIER |= LPIT_MIER_TIE1_MASK;  /* 채널 1 인터럽트 활성화 */
    
    /* 인터럽트 우선순위 설정 */
    S32_NVIC->ICPR[2] |= 1 << (TIMER_IRQ % 32);  /* 대기 플래그 초기화 */
    S32_NVIC->ISER[2] |= 1 << (TIMER_IRQ % 32);  /* IRQ 활성화 */
    S32_NVIC->IP[TIMER_IRQ] = 0x80;              /* 우선순위 레벨 4 */
    
    timer_state.state = TIMER_STOPPED;
    timer_state.expired_flag = 0;
}

void timer_start(uint16_t minutes)
{
    if (minutes == 0)
        return;
    
    timer_state.total_seconds = minutes * 60;
    timer_state.remaining_seconds = timer_state.total_seconds;
    timer_state.expired_flag = 0;
    
    /* 타임아웃 값 계산: 1초 = 40MHz / (40000000 / 1 second) */
    /* 1초 인터럽트를 위해: TVAL = 80MHz / 2 (SPLL2_DIV2) = 40MHz */
    uint32_t timeout_1sec = 40000000;  /* SPLL2_DIV2_CLK에서 1초에 대한 카운트 */
    
    TIMER_MOD->TMR[TIMER_CHANNEL].TVAL = timeout_1sec;
    TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL = 0;
    TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;  /* 채널 활성화 */
    
    timer_state.state = TIMER_RUNNING;
}

void timer_stop(void)
{
    TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL &= ~LPIT_TMR_TCTRL_T_EN_MASK;
    timer_state.state = TIMER_STOPPED;
    timer_state.remaining_seconds = 0;
}

void timer_pause(void)
{
    if (timer_state.state == TIMER_RUNNING)
    {
        TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL &= ~LPIT_TMR_TCTRL_T_EN_MASK;
        /* remaining_seconds는 그대로 유지 */
    }
}

void timer_resume(void)
{
    if (timer_state.state == TIMER_RUNNING && timer_state.remaining_seconds > 0)
    {
        uint32_t timeout_1sec = 40000000;
        TIMER_MOD->TMR[TIMER_CHANNEL].TVAL = timeout_1sec;
        TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
    }
}

timer_state_t timer_get_state(void)
{
    return timer_state.state;
}

uint16_t timer_get_remaining(void)
{
    /* 남은 시간을 분 단위로 반환 */
    return (uint16_t)(timer_state.remaining_seconds / 60);
}

uint8_t timer_is_expired(void)
{
    return timer_state.expired_flag;
}

void timer_clear_flag(void)
{
    timer_state.expired_flag = 0;
}

/*
 * 타이머 카운트다운 핸들러
 * 매초마다 남은 시간을 감소 (LPIT0_Ch1_IRQHandler에서 호출)
 */
void timer_countdown_handler(void)
{
    if (timer_state.remaining_seconds > 0)
    {
        timer_state.remaining_seconds--;
        
        if (timer_state.remaining_seconds == 0)
        {
            timer_state.expired_flag = 1;
            timer_stop();
        }
    }
}
