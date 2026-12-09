/*
 * mode3.c
 * 동작모드 3: 타이머 설정 (SW2/3 = 분 +/-, SW4/5 = 초 +/-, SW1 = 설정 완료)
 * SW1로 설정을 완료하면 타이머가 시작되고 다음 모드로 넘어가며,
 * 타이머는 백그라운드로 카운트다운 -> 0이 되면 부저 -> LED 소등
 */

#include "common.h"

// 1초마다 호출
void mode3_tick(void)
{
  if (timer_running) {
    if (timer_time > 0) {
      timer_time--;
    }
    if (timer_time == 0) {
      timer_running = 0;
      alarm_ticks = ALARM_TICKS;
    }
  }
}

void mode3_button(unsigned int flags)
{
  if (flags & SW2_MASK) {
    timer_time = (timer_time + 60 > TIME_MAX_SEC) ? TIME_MAX_SEC : timer_time + 60;
  }
  if (flags & SW3_MASK) {
    timer_time = (timer_time >= 60) ? timer_time - 60 : 0;
  }
  if (flags & SW4_MASK) {
    timer_time = (timer_time + 1 > TIME_MAX_SEC) ? TIME_MAX_SEC : timer_time + 1;
  }
  if (flags & SW5_MASK) {
    timer_time = (timer_time > 0) ? timer_time - 1 : 0;
  }
}

// SW1: 설정 완료 -> 타이머 시작
void mode3_start(void)
{
  timer_running = (timer_time > 0);
}

// SEG_TICK_S마다 호출: 부저를 울리고, 끝나면 LED 소등
void mode3_alarm_service(void)
{
  if (alarm_ticks > 0) {
    PTC->PTOR = BUZZER_MASK;
    alarm_ticks--;
    if (alarm_ticks == 0) {
      PTC->PCOR = BUZZER_MASK;
      led_off = 1;
    }
  }
}
