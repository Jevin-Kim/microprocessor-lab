/*
 * 7-세그먼트 디스플레이 제어 구현
 * 모드 번호 (0-3) 또는 타이머 카운트다운 표시
 */

#include "display.h"

static const uint8_t segment_codes[10] = {
    0x7E,  /* 0 */
    0x0C,  /* 1 */
    0xB6,  /* 2 */
    0x9E,  /* 3 */
    0xCC,  /* 4 */
    0xDA,  /* 5 */
    0xFA,  /* 6 */
    0x4E,  /* 7 */
    0xFE,  /* 8 */
    0xCE   /* 9 */
};

static const uint8_t digit_select_pins[4] = {
    (1 << 8),   /* Position 0: PTD8 */
    (1 << 9),   /* Position 1: PTD9 */
    (1 << 10),  /* Position 2: PTD10 */
    (1 << 11)   /* Position 3: PTD11 */
};

void display_init(void)
{
    /* PORTD 클록 활성화 */
    PCC->PCCn[SEGMENT_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PTD1-PTD7을 GPIO 출력으로 설정 (세그먼트 데이터) */
    for (uint8_t i = 1; i <= 7; i++)
    {
        SEGMENT_PORT->PCR[i] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    }
    
    /* PTD8-PTD11을 GPIO 출력으로 설정 (자릿수 선택) */
    for (uint8_t i = 8; i <= 11; i++)
    {
        SEGMENT_PORT->PCR[i] = PORT_PCR_MUX(1);  /* MUX = 1: GPIO */
    }
    
    /* 모든 핀을 출력으로 설정 */
    PTD->PDDR |= 0x00000FFE;  /* PTD1-PTD11을 출력으로 */
    
    /* 처음에 모든 세그먼트 끄기 */
    display_clear();
}

void display_digit(uint8_t digit, uint8_t position)
{
    if (digit > 9 || position > 3)
        return;
    
    /* 모든 자릿수 선택 해제 */
    for (uint8_t i = 0; i < 4; i++)
    {
        PTD->PCOR |= digit_select_pins[i];
    }
    
    /* 선택된 자릿수에 대한 세그먼트 데이터 설정 */
    uint8_t segment_code = segment_codes[digit];
    PTD->PDOR = (PTD->PDOR & 0xFFFFF01) | (segment_code << 1);
    
    /* 목표 자릿수 선택 */
    PTD->PSOR |= digit_select_pins[position];
}

void display_number(uint16_t number)
{
    if (number > 9999)
        number = 9999;
    
    uint8_t digits[4];
    digits[3] = number % 10;
    digits[2] = (number / 10) % 10;
    digits[1] = (number / 100) % 10;
    digits[0] = (number / 1000) % 10;
    
    /* 멀티플렉싱을 사용하여 모든 4자릿수 표시 */
    for (uint8_t i = 0; i < 4; i++)
    {
        display_digit(digits[i], i);
        
        /* 멀티플렉싱을 위한 짧은 지연 (10ms) */
        for (volatile uint32_t j = 0; j < 400000; j++);
    }
}

void display_mode(uint8_t mode)
{
    if (mode > 3)
        mode = 3;
    
    /* 첫 번째 자릿수에만 모드 번호 표시 */
    display_digit(mode, 0);
    
    /* 다른 자릿수 지우기 */
    for (uint8_t i = 1; i < 4; i++)
    {
        PTD->PCOR |= digit_select_pins[i];
    }
}

void display_clear(void)
{
    /* 모든 세그먼트와 자릿수 지우기 */
    PTD->PDOR &= 0xFFFFF01;  /* 비트 1-11 지우기 */
    PTD->PCOR |= 0x00000FF0; /* 모든 자릿수 선택 해제 (PTD8-PTD11) */
}
