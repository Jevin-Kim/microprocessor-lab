/*
 * 푸시 버튼 인터럽트 핸들러 헤더
 * 목적: 푸시 버튼의 모드 변경 인터럽트 처리
 */

#ifndef BUTTON_INTERRUPT_H_
#define BUTTON_INTERRUPT_H_

#include "device_registers.h"

/* 버튼 핀 설정 */
#define BUTTON_PORT_INDEX PCC_PORTC_INDEX
#define BUTTON_PORT       PORTC
#define BUTTON_PIN        11

/* 인터럽트 설정 */
#define BUTTON_IRQ        78  /* GPIO PORTC IRQ 번호 */

/* 함수 프로토타입 */
void button_init(void);
void button_enable_interrupt(void);
void button_disable_interrupt(void);
uint8_t button_get_press_flag(void);    /* 버튼이 눌렸으면 1 반환, 아니면 0 */
void button_clear_press_flag(void);
void PORTC_IRQHandler(void);            /* PORTC용 IRQ 핸들러 */

#endif /* BUTTON_INTERRUPT_H_ */
