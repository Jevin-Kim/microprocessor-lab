/* 
 * mode0.c
 * 동작모드 0: 주변 조도에 따른 LED 조명 밝기 자동 조절 모드
 * (주변이 밝으면 조명 어두워짐)
 * 
 * 인터럽트 핸들러는 main.c에서 관리
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// ====[모드 0 동작 함수] ====
void do_mode_0(void) {
  volatile uint32_t adcResultInMv = 0;
  volatile int D = 0;
  
  // 조도 센서(PTC15 = ADC0_SE13) 전압 측정
  convertAdcChan(13);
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
