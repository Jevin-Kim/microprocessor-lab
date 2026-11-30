/*
 * 타이머 제어 헤더
 * 목적: 모드 3 (타이머 모드)을 위해 LPIT을 사용한 카운트다운 타이머
 */

#ifndef TIMER_CONTROL_H_
#define TIMER_CONTROL_H_

#include "device_registers.h"

/* LPIT 설정 */
#define TIMER_MOD       LPIT0
#define TIMER_MOD_INDEX PCC_LPIT_INDEX
#define TIMER_CHANNEL   1  /* 타이머에 LPIT 채널 1 사용 (채널 0은 디스플레이에 사용될 수 있음) */
#define TIMER_IRQ       49  /* 채널 1의 LPIT IRQ 번호 */

/* 타이머 상태 */
typedef enum {
    TIMER_STOPPED = 0,
    TIMER_RUNNING = 1
} timer_state_t;

/* 함수 프로토타입 */
void timer_init(void);
void timer_start(uint16_t minutes);    /* 카운트다운 타이머 시작 (분 단위) */
void timer_stop(void);
void timer_pause(void);
void timer_resume(void);
timer_state_t timer_get_state(void);
uint16_t timer_get_remaining(void);    /* 남은 시간을 초 단위로 반환 */
uint8_t timer_is_expired(void);        /* 타이머 만료 여부 반환 (만료: 1, 미만료: 0) */
void timer_clear_flag(void);

#endif /* TIMER_CONTROL_H_ */
