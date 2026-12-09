/*
 * mode1.c
 * 동작모드 1: 전위차계(PTC14 = ADC0_SE12)로 LED 밝기 수동 조절
 */

#include "common.h"
#include "ADC.h"

void do_mode_1(void)
{
  volatile uint32_t adcResultInMv = 0;
  volatile int D = 0;

  convertAdcChan(12);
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
