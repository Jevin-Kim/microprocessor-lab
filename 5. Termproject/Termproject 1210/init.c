/*
 * init.c
 * 모든 모드가 공유하는 초기화 함수 (부팅 시 한 번만 호출)
 */

#include "common.h"

// ====[워치독 비활성화] ====
void WDOG_disable(void)
{
  WDOG->CNT = 0xD928C520;
  WDOG->TOVAL = 0x0000FFFF;
  WDOG->CS = 0x00002100;
}

// ====[포트 초기화: 버튼, 부저, 7-SEG, LED PWM] ====
void PORT_init(void)
{
  PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
  PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;

  // 버튼: 입력 + 하강엣지 인터럽트 (PTC_VR/PTC_LS는 ADC 아날로그 핀이라 건드리지 않음)
  for (int i = PTC_SW1; i <= PTC_SW5; i++) {
    if (!(SW_ALL_MASK & (1U << i))) continue;   // PTC4 등 스위치가 아닌 핀 제외
    PTC->PDDR &= ~(1U << i);
    PORTC->PCR[i] = PORT_PCR_MUX(1) | (10 << 16);
  }

  // 부저: 출력
  PTC->PDDR |= BUZZER_MASK;
  PORTC->PCR[PTC_buzzer] = PORT_PCR_MUX(1);
  PTC->PCOR = BUZZER_MASK;

  // 7-SEG: 데이터, 자리선택, DP 모두 출력
  for (int i = PTD_FND_DATA_FIRST; i <= PTD_FND_DP; i++) {
    PTD->PDDR |= (1U << i);
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  PTD->PCOR = FND_ALL_MASK | DP_MASK;

  // LED PWM = FTM0_CH1
  PORTD->PCR[PTD_LED] = PORT_PCR_MUX(2);
}

// ====[PWM 초기화] ====
void FTM_init(void)
{
  PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;
  PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010) | PCC_PCCn_CGC_MASK;

  FTM0->SC = FTM_SC_PWMEN1_MASK | FTM_SC_PS(0);
  FTM0->MOD = 8000 - 1;
  FTM0->CNTIN = FTM_CNTIN_INIT(0);

  FTM0->CONTROLS[1].CnSC |= FTM_CnSC_MSB_MASK;
  FTM0->CONTROLS[1].CnSC |= FTM_CnSC_ELSA_MASK;
}

void FTM0_CH1_PWM(int duty)
{
  FTM0->CONTROLS[1].CnV = duty;
  FTM0->SC |= FTM_SC_CLKS(3);
}

// ====[인터럽트 초기화: LPIT0 Ch0(IRQ48), Ch1(IRQ49), PORTC(IRQ61)] ====
void NVIC_init_IRQs(void)
{
  const unsigned int mask = (1U << (48 % 32)) | (1U << (49 % 32)) | (1U << (61 % 32));

  S32_NVIC->ICPR[1] = mask;
  S32_NVIC->ISER[1] = mask;

  S32_NVIC->IP[49] = 0x20;   // Ch1: 7-SEG 갱신 / LED 갱신 (가장 높은 우선순위)
  S32_NVIC->IP[48] = 0x40;   // Ch0: 1초 타이머
  S32_NVIC->IP[61] = 0xB0;   // PORTC: 버튼 (디바운스 지연 중 타이머가 선점 가능)
}

// ====[LPIT0 초기화: 채널별 주기(초) 지정] ====
void LPIT0_init(double ch0_period_s, double ch1_period_s)
{
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;

  LPIT0->MCR = 0x00000001;
  LPIT0->MIER = 0x03;

  LPIT0->TMR[0].TVAL = (uint32_t)(ch0_period_s * LPIT_CLK_HZ + 0.5) - 1;
  LPIT0->TMR[0].TCTRL = 0x00000001;

  LPIT0->TMR[1].TVAL = (uint32_t)(ch1_period_s * LPIT_CLK_HZ + 0.5) - 1;
  LPIT0->TMR[1].TCTRL = 0x00000001;
}
