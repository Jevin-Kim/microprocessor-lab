/*
 * common.c
 * 전역 상태 변수와 7-SEGMENT 출력 (모든 모드 공용)
 */

#include "common.h"

volatile unsigned int mode_number   = 0;
volatile unsigned int light_mode    = 0;
volatile unsigned int led_off       = 0;
volatile unsigned int timer_time    = 0;
volatile unsigned int timer_running = 0;
volatile unsigned int sw_time       = 0;
volatile unsigned int sw_running    = 0;
volatile unsigned int alarm_ticks   = 0;

static const unsigned int FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
static const unsigned int FND_SEL[6]   = {0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000};

/* SEG_TICK_S마다 호출되어 한 자리씩 다중화 출력 */
void Seg_out(void)
{
  static unsigned int digit = 0;
  unsigned int k = digit;
  unsigned int t = (mode_number == 2) ? sw_time : timer_time;
  unsigned int mm = t / 60;
  unsigned int ss = t % 60;
  unsigned int data = 0;

  digit = (digit + 1) % 6;

  switch (k) {
    case 0: data = FND_DATA[mm / 10]; break;
    case 1: data = FND_DATA[mm % 10]; break;
    case 2: data = FND_DATA[ss / 10]; break;
    case 3: data = FND_DATA[ss % 10]; break;
    case 4: data = FND_DATA[0];       break;
    case 5: data = FND_DATA[mode_number]; break;
  }

  PTD->PCOR = FND_ALL_MASK;        /* 세그먼트 + 자리선택 전부 clear. DP는 건드리지 않음 */
  PTD->PSOR = FND_SEL[k] | data;
}
