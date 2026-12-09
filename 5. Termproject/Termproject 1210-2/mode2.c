/* 동작모드 2: 스톱워치 모드 (분 단위 시간 7-SEGMENT에 표시)

[참조한 코드]
- mode3.c (타이머 모드)

[차이점]
- Mode 3: 타이머 (카운트다운) ⬇️
- Mode 2: 스톱워치 (카운트업) ⬆️

[기능]
- SW1: 시작/정지
- SW2: 리셋
- SW3~5: 미사용
- DP: 0.5초마다 토글 (Mode 3과 동일)
*/


#include "device_registers.h"
#include "clocks_and_modes.h"

// [입출력 핀 정의] mode2
#define  PTC_SW1      1      // 스위치 1 - 시작/정지
#define  PTC_SW2      2      // 스위치 2 - 리셋
#define  PTC_SW3      3      // 스위치 3 (미사용)
#define  PTC_SW4      5      // 스위치 4 (미사용)
#define  PTC_SW5      6      // 스위치 5 (미사용)

#define  PTC_buzzer   7      // 부저 (미사용)
#define  PTC_LS      15      // 조도센서
#define  PTC_VR      14      // 가변저항

// PTD 세그먼트
#define  PTD_FND_A     1
#define  PTD_FND_B     2
#define  PTD_FND_C     3
#define  PTD_FND_D     4
#define  PTD_FND_E     5
#define  PTD_FND_F     6
#define  PTD_FND_G     7

#define  PTD_FND_SEL1  8
#define  PTD_FND_SEL2  9
#define  PTD_FND_SEL3  10
#define  PTD_FND_SEL4  11
#define  PTD_FND_SEL5  12
#define  PTD_FND_SEL6  13

#define  PTD_FND_DP    14
#define  PTD_LED       16

void WDOG_disable (void){
  WDOG->CNT=0xD928C520;
  WDOG->TOVAL=0x0000FFFF;
  WDOG->CS = 0x00002100;
}

void PORT_init (void){
  // PORTC 초기화
  PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;
  
  // 버튼 입력 (PTC1, PTC2) - 인터럽트 설정
  for (int i = PTC_SW1; i <= PTC_SW2; i++) {
    PTC->PDDR &= ~(1 << i);
    PORTC->PCR[i] = PORT_PCR_MUX(1);
    PORTC->PCR[i] |= (10<<16);  // 하강 에지 인터럽트
  }
  
  // 부저 출력 설정
  PTC->PDDR |= (1 << PTC_buzzer);
  PORTC->PCR[PTC_buzzer] = PORT_PCR_MUX(1);
  
  // PORTD 초기화
  PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
  
  // 세그먼트 방향
  for (int i = PTD_FND_A; i <= PTD_FND_G; i++) {
    PTD->PDDR |=1<<i;
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  
  // 세그먼트 위치
  for (int i = PTD_FND_SEL1; i <= PTD_FND_SEL6; i++) {
    PTD->PDDR |=1<<i;
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  
  // DP
  PTD->PDDR |=1<<PTD_FND_DP;
  PORTD->PCR[PTD_FND_DP] = PORT_PCR_MUX(1);
  
  // LED PWM
  PORTD->PCR[PTD_LED] = PORT_PCR_MUX(2);
}

void NVIC_init_IRQs(void){
  // PORTC 버튼 인터럽트 (IRQ61)
  S32_NVIC->ICPR[1] |= 1<<(61%32);
  S32_NVIC->ISER[1] |= 1<<(61%32);
  S32_NVIC->IP[61] = 0xB0;
  
  // LPIT ch0, ch1
  S32_NVIC->ICPR[1] |= 1 << (48 % 32);
  S32_NVIC->ISER[1] |= 1 << (48 % 32);
  S32_NVIC->IP[48] = 0x40;   // Ch0(1초 타이머): Ch1보다 낮은 우선순위 -> 부저 동작 중에도 세그먼트 갱신 가능
  
  S32_NVIC->ICPR[1] |= 1 << (49 % 32);
  S32_NVIC->ISER[1] |= 1 << (49 % 32);
  S32_NVIC->IP[49] = 0x20;   // 상위 4비트만 유효 (기존 0x0B는 실제로 0)
}

void LPIT0_init(float ch0_period, float ch1_period){
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;
  
  LPIT0->MCR = 0x00000001;
  LPIT0->MIER = 0x03;

  uint32_t ch0_tval = (uint32_t)(ch0_period * 40000000);  // LPIT 클록 = SPLLDIV2 = 160MHz/4 = 40MHz
  LPIT0->TMR[0].TVAL = ch0_tval;
  LPIT0->TMR[0].TCTRL = 0x00000001;

  uint32_t ch1_tval = (uint32_t)(ch1_period * 40000000);
  LPIT0->TMR[1].TVAL = ch1_tval;
  LPIT0->TMR[1].TCTRL = 0x00000001;
}

// ====[모드 동작 함수] ====
unsigned int Num_time = 0;         // Seg_out()보다 먼저 선언되어야 함
unsigned int timer_running = 0;
unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE};
unsigned int FND_SEL[6]={0x0100,0x0200,0x0400,0x0800,0x1000,0x2000};
unsigned int j = 0;
unsigned int mode_number = 2;  // Mode 2

void Seg_out(void) {
  unsigned int k = j++;
  if (j >= 6) j = 0;
  
  PTD->PCOR = 0x3FFE;  // 세그먼트(1~7) + 자리선택(8~13) 전부 clear (기존 0xfff는 PTD12,13 누락). DP(14)는 유지
  
  int num_MM = Num_time / 60;
  int num_SS = Num_time % 60;
  
  PTD->PSOR = FND_SEL[k];
  
  switch(k) {
    case 0:  // 분 10의 자리
      PTD->PSOR = FND_DATA[num_MM / 10];
      break;
    case 1:  // 분 1의 자리
      PTD->PSOR = FND_DATA[num_MM % 10];
      break;
    case 2:  // 초 10의 자리
      PTD->PSOR = FND_DATA[num_SS / 10];
      break;
    case 3:  // 초 1의 자리
      PTD->PSOR = FND_DATA[num_SS % 10];
      break;
    case 4:  // 모드 10의 자리 (보통 0)
      PTD->PSOR = FND_DATA[0];
      break;
    case 5:  // 모드 1의 자리 (0~3)
      PTD->PSOR = FND_DATA[mode_number];
      break;
  }
}

// ====[타이머 헨들러] ====
int lpit0_ch1_flag_counter = 0;
unsigned int dp_counter = 0;       // DP 토글 카운터 (Ch1 10ms 단위, 50회 = 0.5초)

void LPIT0_Ch1_IRQHandler (void) {
  lpit0_ch1_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF1_MASK;  // write-1-to-clear (|= 는 Ch0 플래그까지 지움)
  
  Seg_out();

  // DP 토글 (0.5초 주기 = 50 × 10ms)
  dp_counter++;
  if (dp_counter >= 50) {
    dp_counter = 0;
    PTD->PTOR |= (1 << PTD_FND_DP);  // 하드웨어 토글
  }
}

// ====[스톱워치 헨들러] ====
int lpit0_ch0_flag_counter = 0;

void LPIT0_Ch0_IRQHandler (void) {
  lpit0_ch0_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF0_MASK;
  
  if (timer_running) {
    // 스톱워치 실행: 계속 증가 (카운트업)
    if (Num_time < 3600) {  // 최대 59분 59초
      Num_time += 1;
    } else {
      Num_time = 0;  // 오버플로우 시 리셋
    }
  }
}

// PORTC 버튼 인터럽트 핸들러
void PORTC_IRQHandler(void){
  unsigned int pressed_button = 0;
  
  if((PORTC->ISFR & (1<<PTC_SW1)) != 0){  // SW1
    pressed_button = 1;
  }
  else if((PORTC->ISFR & (1<<PTC_SW2)) != 0){  // SW2
    pressed_button = 2;
  }

  // 버튼별 처리
  switch(pressed_button){
    case 1:  // SW1: 시작/정지
      timer_running = !timer_running;
      break;
    case 2:  // SW2: 리셋
      Num_time = 0;
      timer_running = 0;
      break;
  }

  // 디바운싱
  for (volatile int i = 0; i < 100000; i++);

  // 인터럽트 플래그 클리어
  PORTC->PCR[PTC_SW1] |= 0x01000000;
  PORTC->PCR[PTC_SW2] |= 0x01000000;
}

int main(void){
  // [시스템 기본 초기화]
  WDOG_disable();
  SOSC_init_8MHz();
  SPLL_init_160MHz();
  NormalRUNmode_80MHz();
  
  // [모듈별 초기화]
  PORT_init();
  NVIC_init_IRQs();
  LPIT0_init(1.0, 0.01);  // 채널 0: 1초, 채널 1: 10ms

  // 메인 루프
  while(1) {
    // 모든 작업은 인터럽트로 처리됨
  }
}