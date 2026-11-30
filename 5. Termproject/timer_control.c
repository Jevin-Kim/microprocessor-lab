/*
 * Timer Control Implementation
 * Uses LPIT channel 1 for countdown timer (Mode 3)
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
    /* Enable clock for LPIT */
    PCC->PCCn[TIMER_MOD_INDEX] &= ~PCC_PCCn_CGC_MASK;
    PCC->PCCn[TIMER_MOD_INDEX] |= PCC_PCCn_PCS(6);  /* Clock source: SPLL2_DIV2_CLK */
    PCC->PCCn[TIMER_MOD_INDEX] |= PCC_PCCn_CGC_MASK;  /* Enable clock */
    
    /* Configure LPIT module */
    TIMER_MOD->MCR = 0;
    TIMER_MOD->MCR |= LPIT_MCR_M_CEN_MASK;  /* Enable LPIT module clock */
    
    /* Configure LPIT channel 1 */
    TIMER_MOD->MIER |= LPIT_MIER_TIE1_MASK;  /* Enable interrupt for channel 1 */
    
    /* Set up interrupt priority */
    S32_NVIC->ICPR[2] |= 1 << (TIMER_IRQ % 32);  /* Clear pending flag */
    S32_NVIC->ISER[2] |= 1 << (TIMER_IRQ % 32);  /* Enable IRQ */
    S32_NVIC->IP[TIMER_IRQ] = 0x80;              /* Priority level 4 */
    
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
    
    /* Calculate timeout value: 1 second = 40MHz / (40000000 / 1 second) */
    /* For 1 second interrupt: TVAL = 80MHz / 2 (SPLL2_DIV2) = 40MHz */
    uint32_t timeout_1sec = 40000000;  /* Counts for 1 second at SPLL2_DIV2_CLK */
    
    TIMER_MOD->TMR[TIMER_CHANNEL].TVAL = timeout_1sec;
    TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL = 0;
    TIMER_MOD->TMR[TIMER_CHANNEL].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;  /* Enable channel */
    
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
        /* Keep remaining_seconds intact */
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
    /* Return remaining time in minutes */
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
 * Timer Countdown Handler
 * Decrements remaining time every second (called from LPIT0_Ch1_IRQHandler)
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
