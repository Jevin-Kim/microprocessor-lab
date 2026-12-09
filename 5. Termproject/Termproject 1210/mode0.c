/*
 * mode0.c
 * 동작모드 0: 주변 조도(CdS)에 따른 LED 밝기 자동 조절 (주변이 밝으면 LED 어두워짐)
 */

#include "common.h"
#include "ADC.h"

void do_mode_0(void)
{
  volatile uint32_t adcResultInMv = 0;
  volatile int D = 0;

  // 조도 센서(PTC15 = ADC0_SE13)
  convertAdcChan(13);
  while (adc_complete() == 0) {}
  adcResultInMv = read_adc_chx();

  if (adcResultInMv <= 1430) {
    D = 0;
  } else if (adcResultInMv >= 4670) {
    D = 7999;
  } else {
    D = (adcResultInMv - 1430) * 8000 / (4670 - 1430);
  }

  FTM0_CH1_PWM(D);
}
