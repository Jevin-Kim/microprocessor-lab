/*
 * common.h
 * 전 모듈 공용 상수, 전역 변수, 함수 선언
 */

#ifndef COMMON_H_
#define COMMON_H_

#include "device_registers.h"

/* LPIT 클록 = SPLLDIV2_CLK = 160MHz / 4 = 40MHz (clocks_and_modes.c의 SPLLDIV2(3)) */
#define LPIT_CLK_HZ       40000000.0

#define TIMER_TICK_S      1.0      /* LPIT Ch0: 타이머/스톱워치 1초 주기 */
#define SEG_TICK_S        0.002    /* LPIT Ch1: 7-SEG 한 자리 갱신 주기 (6자리 = 12ms) */

#define DP_TOGGLE_TICKS   250      /* 250 * 2ms = 0.5s 마다 DP 토글 */
#define LED_UPDATE_TICKS  10       /* 10 * 2ms = 20ms 마다 LED 밝기 갱신 */
#define ALARM_TICKS       500      /* 500 * 2ms = 1s 동안 부저 */

#define TIME_MAX_SEC      3600U
#define LED_OFF_DUTY      8000     /* CnV > MOD(7999) => 가장 어두운 상태(모드 0/1의 D=7999 방향) */

// [입출력 핀 정의]
                          //사용 모듈 이름      | 입출력 기타 특이사항
// =================[PTC]=================
#define PTC_SW1         1    // 스위치 1 (모드 변환)  | 입력, 하강엣지 인터럽트
#define PTC_SW2         2    // 스위치 2              | 입력, 하강엣지 인터럽트
#define PTC_SW3         3    // 스위치 3              | 입력, 하강엣지 인터럽트
#define PTC_SW4         5    // 스위치 4 (PTC4는 미사용) | 입력, 하강엣지 인터럽트
#define PTC_SW5         6    // 스위치 5              | 입력, 하강엣지 인터럽트
#define PTC_buzzer      7    // 부저                  | 출력
#define PTC_VR          14   // 전위차계              | ADC0_SE12 (함수로 설정 X)
#define PTC_LS          15   // 조도센서              | ADC0_SE13 (함수로 설정 X)
// =================[PTD]=================
#define PTD_FND_DATA_FIRST 1   // 7-SEG 데이터 PTD1~7
#define PTD_FND_DATA_LAST  7
#define PTD_FND_SEL_FIRST  8   // 7-SEG 자리선택 PTD8~13
#define PTD_FND_SEL_LAST   13
#define PTD_FND_DP      14   // 7-SEG DP              | 출력
#define PTD_LED         16   // 외부 보드 LED         | FTM0_CH1_PWM

/* 핀 번호 -> 비트마스크 */
#define SW1_MASK    (1U << PTC_SW1)
#define SW2_MASK    (1U << PTC_SW2)
#define SW3_MASK    (1U << PTC_SW3)
#define SW4_MASK    (1U << PTC_SW4)
#define SW5_MASK    (1U << PTC_SW5)
#define SW_ALL_MASK (SW1_MASK | SW2_MASK | SW3_MASK | SW4_MASK | SW5_MASK)

#define BUZZER_MASK (1U << PTC_buzzer)
#define DP_MASK     (1U << PTD_FND_DP)
#define FND_ALL_MASK (((1U << (PTD_FND_SEL_LAST + 1)) - 1) & ~1U)   /* PTD1~13 (DP 제외) = 0x3FFE */

/* ====[전역 상태 (common.c)] ==== */
extern volatile unsigned int mode_number;    /* 현재 동작 모드 0~3 */
extern volatile unsigned int light_mode;     /* LED 조명 동작 (0: 자동, 1: 수동) */
extern volatile unsigned int led_off;        /* 타이머 종료 후 소등 */
extern volatile unsigned int timer_time;     /* 모드 3 타이머 남은 시간(초) */
extern volatile unsigned int timer_running;
extern volatile unsigned int sw_time;        /* 모드 2 스톱워치 시간(초) */
extern volatile unsigned int sw_running;
extern volatile unsigned int alarm_ticks;    /* 부저 남은 tick (0이면 정지) */

void Seg_out(void);

/* ====[init.c] ==== */
void WDOG_disable(void);
void PORT_init(void);
void FTM_init(void);
void FTM0_CH1_PWM(int duty);
void NVIC_init_IRQs(void);
void LPIT0_init(double ch0_period_s, double ch1_period_s);

/* ====[mode0.c ~ mode3.c] ==== */
void do_mode_0(void);
void do_mode_1(void);
void mode2_tick(void);
void mode2_button(unsigned int flags);
void mode3_tick(void);
void mode3_button(unsigned int flags);
void mode3_start(void);
void mode3_alarm_service(void);

#endif /* COMMON_H_ */
