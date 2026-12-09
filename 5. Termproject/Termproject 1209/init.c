/* 
 * init.c
 * 모든 모드가 공유하는 초기화 함수 모음
 * Mode 0, 1, 2, 3에서 중복되는 초기화 코드를 통합
 */

#include "device_registers.h"
#include "clocks_and_modes.h"

// ====[시스템 기본 초기화] ====
void WDOG_disable(void){
  WDOG->CNT = 0xD928C520;
  WDOG->TOVAL = 0x0000FFFF;
  WDOG->CS = 0x00002100;
}

// ====[PWM 관련 초기화] ====
void FTM_init(void){
  PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;
  PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010) | PCC_PCCn_CGC_MASK;

  FTM0->SC = FTM_SC_PWMEN1_MASK | FTM_SC_PS(0);
  FTM0->MOD = 8000-1;
  FTM0->CNTIN = FTM_CNTIN_INIT(0);

  FTM0->CONTROLS[1].CnSC |= FTM_CnSC_MSB_MASK;
  FTM0->CONTROLS[1].CnSC |= FTM_CnSC_ELSA_MASK;
}

void FTM0_CH1_PWM(int i){
  FTM0->CONTROLS[1].CnV = i;
  FTM0->SC |= FTM_SC_CLKS(3);
}

// ====[타이머 관련 초기화] ====
void NVIC_init_IRQs_basic(void){
  // LPIT ch0 overflow
  S32_NVIC->ICPR[1] |= 1 << (48 % 32);
  S32_NVIC->ISER[1] |= 1 << (48 % 32);
  S32_NVIC->IP[48] = 0xA0;
}

void NVIC_init_IRQs_extended(void){
  // PORTC 버튼 인터럽트 (IRQ61)
  S32_NVIC->ICPR[1] |= 1<<(61%32);
  S32_NVIC->ISER[1] |= 1<<(61%32);
  S32_NVIC->IP[61] = 0xB0;
  
  // LPIT ch0, ch1
  S32_NVIC->ICPR[1] |= 1 << (48 % 32);
  S32_NVIC->ISER[1] |= 1 << (48 % 32);
  S32_NVIC->IP[48] = 0x00;
  
  S32_NVIC->ICPR[1] |= 1 << (49 % 32);
  S32_NVIC->ISER[1] |= 1 << (49 % 32);
  S32_NVIC->IP[49] = 0x0B;
}

void LPIT0_init_basic(void){
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;
  
  LPIT0->MCR = 0x00000001;
  LPIT0->MIER = 0x01;
  LPIT0->TMR[0].TVAL = 40000000;
  LPIT0->TMR[0].TCTRL = 0x00000001;
}

void LPIT0_init_extended(float ch0_period, float ch1_period){
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;
  
  LPIT0->MCR = 0x00000001;
  LPIT0->MIER = 0x03;

  uint32_t ch0_tval = (uint32_t)(ch0_period * 80000000);
  LPIT0->TMR[0].TVAL = ch0_tval;
  LPIT0->TMR[0].TCTRL = 0x00000001;

  uint32_t ch1_tval = (uint32_t)(ch1_period * 80000000);
  LPIT0->TMR[1].TVAL = ch1_tval;
  LPIT0->TMR[1].TCTRL = 0x00000001;
}

// ====[포트 핀 초기화] ====
void PORT_init_basic(void){
  // PORTD 기본 초기화 (LED PWM용)
  PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
  PORTD->PCR[16] |= PORT_PCR_MUX(2);  // PTD16 = FTM0_CH1_PWM
}

void PORT_init_extended(void){
  // PORTC 버튼 초기화
  PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;
  
  // 버튼 입력 (PTC1~3, 5~6) - 인터럽트 설정
  for (int i = 1; i <= 6; i++) {
    if (i == 4) continue;
    PTC->PDDR &= ~(1 << i);
    PORTC->PCR[i] = PORT_PCR_MUX(1);
    PORTC->PCR[i] |= (10<<16);
  }
  
  // 부저 출력
  PTC->PDDR |= (1 << 7);
  PORTC->PCR[7] = PORT_PCR_MUX(1);
  
  // PORTD 세그먼트 초기화
  PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
  
  // 세그먼트 데이터 (PTD1~7)
  for (int i = 1; i <= 7; i++) {
    PTD->PDDR |= 1<<i;
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  
  // 세그먼트 선택 (PTD8~13)
  for (int i = 8; i <= 13; i++) {
    PTD->PDDR |= 1<<i;
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  
  // DP (PTD14)
  PTD->PDDR |= 1<<14;
  PORTD->PCR[14] = PORT_PCR_MUX(1);
  
  // LED PWM (PTD16)
  PORTD->PCR[16] = PORT_PCR_MUX(2);
}
