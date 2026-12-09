/* 동작모드  3: 타이머 설정 모드(분 단위 시간 7-SEGMENT에 표시, LED 조명은 앞서 설정된 동작)

[사용된 코드]
- exd8-1.c 
<차이점>
                조도센서            |  가변저항
ADC 채널          13             | 12
센서            Cds조도센서 PTC15   | 가변저항 PTC 14
conbertadcan    13              | 12
이 외, 변환로직, PWM 출력 알고리즘은 똑같다.



*/


#include "device_registers.h"            /* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"

// [입출력 핀 정의] mode3
                          //사용 모듈 이름                  | 입출력 기타 특이사항       | 사용 Function 등 세부사항
// =================[PTC]=================             |                    |
# define  PTC_SW1      1      //스위치 1                  | 입력(함수로 설정 X)       | 모드 변환
# define  PTC_SW2      2      //스위치 2                  | 입력(함수로 설정 X)       | 분 증가
# define  PTC_SW3      3      //스위치 3                  | 입력(함수로 설정 X)       | 분 감소
// PTC 4는 디버깅 통신용 핀이라서 쓸 수 없다.
# define  PTC_SW4      5      //스위치 4                  | 입력(함수로 설정 X)       | 초 증가
# define  PTC_SW5      6      //스위치 5                  | 입력(함수로 설정 X)       | 초 감소

# define  PTC_buzzer   7      //부저                     | 출력(함수로 설정 X)       | 타이머 종료 시 울림

# define  PTC_buzzer   7      //부저                     | 출력(함수로 설정 X)       | 타이머 종료 시 울림
# define  PTC_LS      15      //조도센서                   | 입력(함수로 설정 X)       | 조도센서, 보드 특성 상 함수 내에 쓸 일은 없지만, 중복 사용을 피하기 위해 기입함
# define  PTC_VR      14      //가변저항                   | 입렵(함수로 설정 X)       | 가변저항, 보드 특성 상 함수 내에 쓸 일은 없지만, 중복 사용을 피하기 위해 기입함
// =================[PTD]=================             |                     | 
// <세그먼트 관련>
#define  PTD_FND_A     1      //7-Segment Data (a)     | 출력 (GPIO)           | FND_DATA bit 1 (상단 가로)
#define  PTD_FND_B     2      //7-Segment Data (b)     | 출력 (GPIO)           | FND_DATA bit 2 (우상단 세로)
#define  PTD_FND_C     3      //7-Segment Data (c)     | 출력 (GPIO)           | FND_DATA bit 3 (우하단 세로)
#define  PTD_FND_D     4      //7-Segment Data (d)     | 출력 (GPIO)           | FND_DATA bit 4 (하단 가로)
#define  PTD_FND_E     5      //7-Segment Data (e)     | 출력 (GPIO)           | FND_DATA bit 5 (좌하단 세로)
#define  PTD_FND_F     6      //7-Segment Data (f)     | 출력 (GPIO)           | FND_DATA bit 6 (좌상단 세로)
#define  PTD_FND_G     7      //7-Segment Data (g)     | 출력 (GPIO)           | FND_DATA bit 7 (중앙 가로)

#define  PTD_FND_SEL1  8      //7-Segment Select 1     | 출력 (GPIO)           | FND_SEL[0] (0x0100), 1000의 자리(num3)
#define  PTD_FND_SEL2  9      //7-Segment Select 2     | 출력 (GPIO)           | FND_SEL[1] (0x0200), 100의 자리(num2)
#define  PTD_FND_SEL3  10     //7-Segment Select 3     | 출력 (GPIO)           | FND_SEL[2] (0x0400), 10의 자리(num1)
#define  PTD_FND_SEL4  11     //7-Segment Select 4     | 출력 (GPIO)           | FND_SEL[3] (0x0800), 1의 자리(num0)
#define  PTD_FND_SEL5  12     //7-Segment Select 5     | 출력 (GPIO)           | FND_SEL[3] (0x0800), 1의 자리(num0)
#define  PTD_FND_SEL6  13     //7-Segment Select 6     | 출력 (GPIO)           | FND_SEL[3] (0x0800), 1의 자리(num0)

#define  PTD_FND_DP    14     //7-Segment Data (:)     | 출력 (GPIO)           | FND_DATA bit : (0.5초마다 딸깍딸깍)

#define  PTD_LED       16     //외부 보드 LED              | 출력 (PWM)            | FTM0_CH1_PWM (기존 조명 밝기 유지)

void WDOG_disable (void){   // 시스템 기본 초기화 1
  WDOG->CNT=0xD928C520;     /* Unlock watchdog       */
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value    */
  WDOG->CS = 0x00002100;    /* Disable watchdog       */
}

void PORT_init (void){      // 포트 핀 정의
  // ===============PORTC 초기화=====================
  /* Enable clock for PORT C */
  PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;
  
  // 버튼 입력 (PTC1~3, 5~6) - 인터럽트 설정
  for (int i = PTC_SW1; i <= PTC_SW5; i++) {
    if (i == 4) continue;  // PTC4는 디버깅용이므로 스킵
    PTC->PDDR &= ~(1 << i);                   // 입력 방향 설정
    PORTC->PCR[i] = PORT_PCR_MUX(1);          // GPIO로 설정
    PORTC->PCR[i] |= (10<<16);  // 하강 에지(버튼 누를 때) 인터럽트 활성화
  }
  
  // 부저 출력 (PTC7)
  PTC->PDDR |= (1 << PTC_buzzer);  // 출력 방향 설정
  PORTC->PCR[PTC_buzzer] = PORT_PCR_MUX(1);  // GPIO로 설정
  
  // ===============PORTD 초기화=====================
  /* Enable clock for PORT D */
  PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
  
  //세그먼트 방향
  for (int i = PTD_FND_A; i <= PTD_FND_G; i++) {
    /* 방향 : Port PTD_FND_A ~ G : MUX = 출력 */
    PTD->PDDR |=1<<i;       
    /* 기능 : Port PTD_FND_A ~ G : MUX = GPIO */
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  //세그먼트 위치
  for (int i = PTD_FND_SEL1; i <= PTD_FND_SEL6; i++) {
    /* 방향 : Port PTD_SEL0 ~ 3 : MUX = 출력 */
    PTD->PDDR |=1<<i;       
    /* 기능 : Port PTD_SEL0 ~ 3 : MUX = GPIO */
    PORTD->PCR[i] = PORT_PCR_MUX(1);
  }
  //세그먼트 DP
   PTD->PDDR |=1<<PTD_FND_DP;       
   PORTD->PCR[PTD_FND_DP] = PORT_PCR_MUX(1);
   
  // LED PWM 출력
  PORTD->PCR[PTD_LED] = PORT_PCR_MUX(2);  // FTM0_CH1_PWM로 설정
}

void NVIC_init_IRQs(void){  // 타이머 인터럽트 관련 초기화 1
	// PORTC 버튼 인터럽트 설정 (IRQ61)
	S32_NVIC->ICPR[1] |= 1<<(61%32);  // 대기 중인 인터럽트 취소
	S32_NVIC->ISER[1] |= 1<<(61%32);  // 인터럽트 활성화
	S32_NVIC->IP[61] = 0xB0;           // 우선순위 설정
	
	// LPIT ch0 overflow set
	S32_NVIC->ICPR[1] |= 1 << (48 % 32);
	S32_NVIC->ISER[1] |= 1 << (48 % 32);
  S32_NVIC->IP[48] = 0x40;   // Ch0(1초 타이머): Ch1보다 낮은 우선순위 -> 부저 동작 중에도 세그먼트 갱신 가능
	
	// LPIT ch1 overflow set
	S32_NVIC->ICPR[1] |= 1 << (49 % 32);
	S32_NVIC->ISER[1] |= 1 << (49 % 32);
	S32_NVIC->IP[49] = 0x20;   // 상위 4비트만 유효 (기존 0x0B는 실제로 0)
}

void LPIT0_init(float ch0_period, float ch1_period){
  // ch0_period, ch1_period: 초 단위 (예: 0.5, 1.0)
  // LPIT 클록: SPLLDIV2 = 160MHz / 4 = 40MHz
  
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs 		*/
  
  LPIT0->MCR = 0x00000001;  
  LPIT0->MIER = 0x03;  /* TIE0=1, TIE1=1: Timer Interrupt Enabled for Chan 0,1 */

  // Channel 0 설정 (Num_time 카운팅)
  uint32_t ch0_tval = (uint32_t)(ch0_period * 40000000);  // 초를 클록 수로 변환
  LPIT0->TMR[0].TVAL = ch0_tval;
  LPIT0->TMR[0].TCTRL = 0x00000001;  // T_EN=1

  // Channel 1 설정 (세그먼트 스위프)
  uint32_t ch1_tval = (uint32_t)(ch1_period * 40000000);  // 초를 클록 수로 변환
  LPIT0->TMR[1].TVAL = ch1_tval;
  LPIT0->TMR[1].TCTRL = 0x00000001;  // T_EN=1
}



// ====[모드 동작 함수] ====
unsigned int Num_time = 0;         // 카운팅하는 총 시간 (단위: 초) - Seg_out()보다 먼저 선언되어야 함
unsigned int timer_running = 0;    // 타이머 실행 중 플래그
unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE}; // 0~9 number
unsigned int FND_SEL[6]={0x0100,0x0200,0x0400,0x0800,0x1000,0x2000}; //6개 세그먼트
unsigned int j = 0; /*FND select pin index */
unsigned int mode_number = 3;  // 현재 모드 (0~3)

void Seg_out(void) {    //세그먼트 출력
  unsigned int k = j++;
  if (j >= 6) j = 0;
  
  PTD->PCOR = 0x3FFE;  // 잔상 제거: 세그먼트(1~7) + 자리선택(8~13) clear (기존 0xfff는 PTD12,13 누락). DP(14)는 유지
  
  int num_MM = Num_time / 60;  // 분
  int num_SS = Num_time % 60;  // 초
  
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
int lpit0_ch1_flag_counter = 0;    // LPIT0 CH1 타이머 카운터
unsigned int dp_counter = 0;       // DP 토글 카운터 (Ch1 10ms 단위, 50회 = 0.5초)

void LPIT0_Ch1_IRQHandler (void) {
  lpit0_ch1_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF1_MASK;  // write-1-to-clear (|= 는 Ch0 플래그까지 지움)
  
  // 세그먼트 출력 (약 100Hz로 갱신)
  Seg_out();

  // DP 토글 (0.5초 주기 = 50 × 10ms)
  dp_counter++;
  if (dp_counter >= 50) {
    dp_counter = 0;
    PTD->PTOR |= (1 << PTD_FND_DP);  // 하드웨어 토글
  }
}

// ====[헨들러 함수] ====
int lpit0_ch0_flag_counter = 0;    // LPIT0 타이머 카운터

void LPIT0_Ch0_IRQHandler (void) {
  lpit0_ch0_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF0_MASK;
  
  // 타이머 미실행(설정 모드)일 때는 시간이 변하지 않음 (버튼으로만 설정)
  if (timer_running) {
    // 타이머 실행 중: 카운트다운
    if (Num_time > 0) {
      Num_time -= 1;
    } else {
      // 타이머 종료
      timer_running = 0;
      PTC->PCOR |= (1 << PTC_buzzer);  // 부저 OFF 상태에서 시작
      
      // 약 0.5초 동안 부저 울림 (한 사이클 약 0.15ms x 3000)
      for (int i = 0; i < 3000; i++) {
        PTC->PSOR |= (1 << PTC_buzzer);  // 부저 ON
        for (volatile int j = 0; j < 1000; j++);  // 간단한 딜레이
        PTC->PCOR |= (1 << PTC_buzzer);  // 부저 OFF
        for (volatile int j = 0; j < 1000; j++);  // 간단한 딜레이
      }
    }
  }
}

// PORTC 버튼 인터럽트 핸들러
void PORTC_IRQHandler(void){
  unsigned int pressed_button = 0;
  
  // 어떤 핀에서 인터럽트가 발생했는지 확인
  if((PORTC->ISFR & (1<<PTC_SW1)) != 0){  // SW1
    pressed_button = 1;
  }
  else if((PORTC->ISFR & (1<<PTC_SW2)) != 0){  // SW2
    pressed_button = 2;
  }
  else if((PORTC->ISFR & (1<<PTC_SW3)) != 0){  // SW3
    pressed_button = 3;
  }
  else if((PORTC->ISFR & (1<<PTC_SW4)) != 0){  // SW4
    pressed_button = 4;
  }
  else if((PORTC->ISFR & (1<<PTC_SW5)) != 0){  // SW5
    pressed_button = 5;
  }

  // 버튼별 처리 (인터럽트에서 직접 실행)
  switch(pressed_button){
    case 1:  // SW1 (모드 변환/타이머 시작/중지)
      if (!timer_running && Num_time > 0) {
        timer_running = 1;  // 타이머 시작
      } else if (timer_running) {
        timer_running = 0;  // 타이머 중지
      }
      break;
    case 2:  // SW2 (분 증가)
      if (!timer_running && Num_time + 60 <= 3600) {
        Num_time += 60;
      }
      break;
    case 3:  // SW3 (분 감소)
      if (!timer_running && Num_time >= 60) {
        Num_time -= 60;
      }
      break;
    case 4:  // SW4 (초 증가)
      if (!timer_running && Num_time < 3600) {
        Num_time += 1;
      }
      break;
    case 5:  // SW5 (초 감소)
      if (!timer_running && Num_time > 0) {
        Num_time -= 1;
      }
      break;
  }

  // 디바운싱 (인터럽트에서 처리)
  for (volatile int i = 0; i < 100000; i++);

  // 인터럽트 플래그 클리어
  PORTC->PCR[PTC_SW1] |= 0x01000000;
  PORTC->PCR[PTC_SW2] |= 0x01000000;
  PORTC->PCR[PTC_SW3] |= 0x01000000;
  PORTC->PCR[PTC_SW4] |= 0x01000000;
  PORTC->PCR[PTC_SW5] |= 0x01000000;
}

int main(void){
 // [시스템 기본 초기화]
   WDOG_disable();         // 시스템 기본 초기화 1
   SOSC_init_8MHz();       // 시스템 기본 초기화 2
   SPLL_init_160MHz();     // 시스템 기본 초기화 3
   NormalRUNmode_80MHz();  // 시스템 기본 초기화 4
 // [모듈별 초기화]
   PORT_init();            // 포트 핀 정의
   NVIC_init_IRQs();       // 타이머 & 버튼 인터럽트 관련 초기화
   LPIT0_init(1.0, 0.01);  // 채널 0: 1초, 채널 1: 10ms (세그먼트 스위프)

   // 메인 루프: 순수하게 타이머 역할만 수행
   // 모든 버튼 처리는 PORTC_IRQHandler에서 인터럽트로 처리됨
   while(1) {
     // 아무것도 하지 않음 - 모든 작업은 인터럽트로 처리됨
   }
}
