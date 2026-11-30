/*
 * 부저 제어 구현
 * PWM 기반 알람 부저
 */

#include "buzzer.h"

void buzzer_init(void)
{
    /* PORTC 클록 활성화 */
    PCC->PCCn[BUZZER_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PORTC16을 GPIO 출력으로 설정 */
    BUZZER_PORT->PCR[BUZZER_PIN] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    
    /* PORTC16을 출력으로 설정 */
    PTC->PDDR |= (1 << BUZZER_PIN);
    
    /* 처음에 부저 끄기 */
    PTC->PCOR |= (1 << BUZZER_PIN);
}

void buzzer_on(void)
{
    PTC->PSOR |= (1 << BUZZER_PIN);
}

void buzzer_off(void)
{
    PTC->PCOR |= (1 << BUZZER_PIN);
}

void buzzer_beep(uint16_t duration_ms, uint8_t beep_count)
{
    /*
     * 비프음 패턴 생성: 온/오프 사이클
     * duration_ms: 각 비프음의 지속시간 (밀리초)
     * beep_count: 비프음의 횟수
     */
    
    for (uint8_t i = 0; i < beep_count; i++)
    {
        /* 부저 켜기 */
        buzzer_on();
        
        /* duration_ms 대기 */
        uint32_t loop_count = (duration_ms * 40000) / 1000;  /* ~40MHz 클록 틱 */
        for (volatile uint32_t j = 0; j < loop_count; j++);
        
        /* 부저 끄기 */
        buzzer_off();
        
        /* 비프음 사이의 대기 (비프음과 같은 지속시간) */
        if (i < beep_count - 1)
        {
            for (volatile uint32_t j = 0; j < loop_count; j++);
        }
    }
}
