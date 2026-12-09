/* 
 * mode1.c
 * 동작모드 1: 로터리스위치(전위차계)로 LED 조명 밝기 수동 조절 모드
 * (Mode 0과 유사하지만 가변저항(ADC12) 사용)
 * 
 * 인터럽트 핸들러는 main.c에서 관리
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// ====[모드 1 동작 함수] ====
void do_mode_1(void) {
  volatile uint32_t adcResultInMv = 0;
  volatile int D = 0;
  
  // 가변저항(PTC14 = ADC0_SE12) 전압 측정
  convertAdcChan(12);
  while (adc_complete() == 0) {}
  adcResultInMv = read_adc_chx();

  // 측정 전압을 PWM CnV 값으로 변환
  if (adcResultInMv <= 1430) {
    D = 0;
  } else if (adcResultInMv >= 4670) {
    D = 7999;
  } else {
    D = (adcResultInMv - 1430) * 8000 / (4670 - 1430);
  }

  FTM0_CH1_PWM(D);
}
