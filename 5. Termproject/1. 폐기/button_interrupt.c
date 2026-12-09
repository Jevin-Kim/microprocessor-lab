/*
 * 푸시 버튼 인터럽트 핸들러 구현
 * 디바운싱을 사용한 모드 변경 처리
 */

#include "button_interrupt.h"

volatile static uint8_t button_press_flag = 0;
volatile static uint32_t button_debounce_counter = 0;
#define DEBOUNCE_TIME 2000000  /* 80MHz에서 약 25ms 디바운스 */

void button_init(void)
{
    /* PORTC 클록 활성화 */
    PCC->PCCn[BUTTON_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PORTC11을 GPIO 입력으로 설정 */
    BUTTON_PORT->PCR[BUTTON_PIN] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    BUTTON_PORT->PCR[BUTTON_PIN] |= (10 << 16);     /* IRQC = 10: 하강 엣지 인터럽트 */
    
    /* PORTC11을 입력으로 설정 (PDDR의 비트 = 0) */
    PTC->PDDR &= ~(1 << BUTTON_PIN);
    
    button_press_flag = 0;
    button_debounce_counter = 0;
}

void button_enable_interrupt(void)
{
    /* NVIC에서 PORTC 인터럽트 설정 */
    S32_NVIC->ICPR[2] |= 1 << (BUTTON_IRQ % 32);  /* 대기 플래그 초기화 */
    S32_NVIC->ISER[2] |= 1 << (BUTTON_IRQ % 32);  /* IRQ 활성화 */
    S32_NVIC->IP[BUTTON_IRQ] = 0x80;              /* 우선순위 레벨 4 */
}

void button_disable_interrupt(void)
{
    S32_NVIC->ICER[2] |= 1 << (BUTTON_IRQ % 32);  /* IRQ 비활성화 */
}

uint8_t button_get_press_flag(void)
{
    return button_press_flag;
}

void button_clear_press_flag(void)
{
    button_press_flag = 0;
}

/*
 * 버튼 누름 핸들러
 * 버튼이 눌렸을 때 PORTC_IRQHandler에서 호출
 */
void button_press_handler(void)
{
    /* 간단한 디바운싱: 최근에 이미 눌렸으면 무시 */
    if (button_press_flag == 0)
    {
        button_press_flag = 1;
    }
}

/*
 * 주의: PORTC_IRQHandler는 interrupt_handlers.c에서 정의됨
 * 다른 인터럽트 핸들러와의 충돌 방지
 */
