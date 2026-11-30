/*
 * 모드 관리자 헤더
 * 목적: 4가지 동작 모드 및 상태 전환 관리
 */

#ifndef MODE_MANAGER_H_
#define MODE_MANAGER_H_

#include "device_registers.h"

/* 동작 모드 */
typedef enum {
    MODE_AUTO = 0,       /* 자동 모드: CdS 센서가 밝기 제어 */
    MODE_MANUAL = 1,     /* 수동 모드: 가변저항이 밝기 제어 */
    MODE_CUSTOM = 2,     /* 사용자정의 모드: 고정 밝기 */
    MODE_TIMER = 3       /* 타이머 모드: 타이머 카운트다운, 프리셋 밝기 사용 */
} mode_t;

/* 모드 관리자 상태 */
typedef struct {
    mode_t current_mode;
    uint8_t brightness_auto;      /* 자동 모드 밝기 */
    uint8_t brightness_manual;    /* 수동 모드 밝기 */
    uint8_t brightness_custom;    /* 사용자정의 모드 밝기 */
    uint8_t timer_minutes;        /* 타이머 모드 지속시간 (분) */
    uint8_t led_on;               /* LED 온/오프 플래그 */
} mode_state_t;

/* 함수 프로토타입 */
void mode_manager_init(void);
mode_t mode_manager_get_current_mode(void);
void mode_manager_set_mode(mode_t new_mode);
void mode_manager_next_mode(void);
void mode_manager_update(void);    /* 현재 모드에 따라 밝기/상태 업데이트 */
void mode_manager_set_brightness(uint8_t brightness);
uint8_t mode_manager_get_brightness(void);

#endif /* MODE_MANAGER_H_ */
