/*
 * main.c
 * 모드 전환(SW1), 인터럽트 핸들러, 초기화 순서
 *
 * 모든 하드웨어는 부팅 시 한 번만 초기화하고, mode_number로 동작만 분기한다.
 */

#include "common.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// ====[LED 갱신: 모드 0/1이면 해당 모드 동작, 모드 2/3에서는 직전 조명 동작 유지] ====
static void LED_update(void)
{
  if (mode_number <= 1) {
    light_mode = mode_number;
  }

  if (led_off) {
    FTM0_CH1_PWM(LED_OFF_DUTY);
  } else if (light_mode == 0) {
    do_mode_0();
  } else {
    do_mode_1();
  }
}

// ====[SW1: 다음 모드로 전환 (0->1->2->3->0)] ====
static void Mode_next(void)
{
  if (mode_number == 3) {
    mode3_start();            // 모드 3에서 SW1 = 타이머 설정 완료
  }
  mode_number = (mode_number + 1) % 4;

  // 부저 정지, LED 소등 해제
  alarm_ticks = 0;
  PTC->PCOR = BUZZER_MASK;
  led_off = 0;
}

// ====[LPIT0 Ch0: 1초 주기] ====
void LPIT0_Ch0_IRQHandler(void)
{
  LPIT0->MSR = LPIT_MSR_TIF0_MASK;   // write-1-to-clear (|= 사용 시 Ch1 플래그까지 지워짐)

  mode2_tick();
  mode3_tick();
}

// ====[LPIT0 Ch1: SEG_TICK_S 주기] ====
void LPIT0_Ch1_IRQHandler(void)
{
  static unsigned int dp_cnt = 0;
  static unsigned int led_cnt = 0;

  LPIT0->MSR = LPIT_MSR_TIF1_MASK;

  Seg_out();

  if (++dp_cnt >= DP_TOGGLE_TICKS) {
    dp_cnt = 0;
    PTD->PTOR = DP_MASK;
  }

  mode3_alarm_service();

  if (++led_cnt >= LED_UPDATE_TICKS) {
    led_cnt = 0;
    LED_update();
  }
}

// ====[PORTC: 버튼 하강엣지] ====
void PORTC_IRQHandler(void)
{
  unsigned int flags = PORTC->ISFR;

  if (flags & SW1_MASK) {
    Mode_next();
  } else if (mode_number == 2) {
    mode2_button(flags);
  } else if (mode_number == 3) {
    mode3_button(flags);
  }

  for (volatile int i = 0; i < 100000; i++);   // 디바운싱

  PORTC->ISFR = 0xFFFFFFFF;                     // 지연 중 발생한 바운스 플래그까지 clear
}

int main(void)
{
  WDOG_disable();
  SOSC_init_8MHz();
  SPLL_init_160MHz();
  NormalRUNmode_80MHz();

  PORT_init();
  FTM_init();
  ADC_init();
  NVIC_init_IRQs();
  LPIT0_init(TIMER_TICK_S, SEG_TICK_S);

  for (;;) {
    // 모든 동작은 인터럽트에서 처리
  }
}
