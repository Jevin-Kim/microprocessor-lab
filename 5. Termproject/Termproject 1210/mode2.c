/*
 * mode2.c
 * 동작모드 2: 스톱워치 (SW2 = 시작/정지, SW3 = 리셋)
 */

#include "common.h"

// 1초마다 호출 (모드와 무관하게 sw_running이면 계속 증가)
void mode2_tick(void)
{
  if (sw_running) {
    sw_time = (sw_time + 1) % TIME_MAX_SEC;
  }
}

void mode2_button(unsigned int flags)
{
  if (flags & SW2_MASK) {
    sw_running = !sw_running;
  }
  if (flags & SW3_MASK) {
    sw_time = 0;
    sw_running = 0;
  }
}
