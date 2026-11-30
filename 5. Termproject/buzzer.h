/*
 * 부저 제어 헤더
 * 목적: 타이머 만료 시 알람 소리 생성
 */

#ifndef BUZZER_H_
#define BUZZER_H_

#include "device_registers.h"

/* 부저 핀 설정 */
#define BUZZER_PORT_INDEX PCC_PORTC_INDEX
#define BUZZER_PORT       PORTC
#define BUZZER_PIN        16

/* 함수 프로토타입 */
void buzzer_init(void);
void buzzer_on(void);
void buzzer_off(void);
void buzzer_beep(uint16_t duration_ms, uint8_t beep_count);  /* 타이머 만료 시 비프음 패턴 */

#endif /* BUZZER_H_ */
