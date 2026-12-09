/*
 * 인터럽트 핸들러 중앙 관리
 * 모든 IRQ 핸들러를 여기에 정의하여 충돌 방지
 */

#include "device_registers.h"
#include "timer_control.h"
#include "button_interrupt.h"

/*
 * LPIT0 채널 1 인터럽트 핸들러
 * 타이머 카운트다운을 위해 매초 호출
 */
void LPIT0_Ch1_IRQHandler(void)
{
    /* 인터럽트 플래그 초기화 */
    LPIT0->MSR |= LPIT_MSR_TIF1_MASK;
    
    /* 타이머 제어 핸들러 호출 */
    extern void timer_countdown_handler(void);
    timer_countdown_handler();
}

/*
 * PORTC 인터럽트 핸들러
 * PORTC11의 버튼 누름 처리
 */
void PORTC_IRQHandler(void)
{
    /* PORTC11에서 인터럽트가 왔는지 확인 */
    if (PORTC->PCR[11] & PORT_PCR_ISF_MASK)
    {
        /* 인터럽트 플래그 초기화 */
        PORTC->PCR[11] |= PORT_PCR_ISF_MASK;
        
        /* 버튼 핸들러 호출 */
        extern void button_press_handler(void);
        button_press_handler();
    }
}
