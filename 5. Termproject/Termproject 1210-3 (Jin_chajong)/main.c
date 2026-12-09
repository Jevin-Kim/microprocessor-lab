#include "device_registers.h"            /* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"
#include "ADC.h"

// [입출력 핀 정의] mode3
                          //사용 모듈 이름                  | 입출력 기타 특이사항       | 사용 Function 등 세부사항
// =================[PTC]=================             |                    |
# define  PTC_SW1      1      //스위치 1                  | 입력(함수로 설정 X)       | 모드 변환
# define  PTC_SW2      2      //스위치 2                  | 입력(함수로 설정 X)       | 모드 3: 설정 자릿수 이동
# define  PTC_SW3      3      //스위치 3                  | 입력(함수로 설정 X)       | 모드 3: 선택 자릿수 +1
// PTC 4는 디버깅 통신용 핀이라서 쓸 수 없다.
# define  PTC_SW4      5      //스위치 4                  | 입력(함수로 설정 X)       | 모드 3: 선택 자릿수 -1
# define  PTC_SW5      6      //스위치 5                  | 입력(함수로 설정 X)       | 모드 3: 타이머 설정 시작/완료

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

void FTM_init (void){           // PWM관련 초기화 1
  //FTM0 clocking
  PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;    //Ensure clk diabled for config
  PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010)    //Clocksrc=1, 8MHz SIRCDIV1_CLK
                | PCC_PCCn_CGC_MASK;                  //Enable clock for FTM regs

  //FTM0 Initialization
  FTM0->SC = FTM_SC_PWMEN1_MASK                       //Enable PWM channel 1output
        |FTM_SC_PS(0);                                //Prescaler = 1
  FTM0->MOD = 8000-1;                                 //FTM0 counter final value (used for PWM mode)
  FTM0->CNTIN = FTM_CNTIN_INIT(0);

  FTM0->CONTROLS[1].CnSC |=FTM_CnSC_MSB_MASK;
  FTM0->CONTROLS[1].CnSC |=FTM_CnSC_ELSA_MASK;        /* FTM0 ch1: edge-aligned PWM, low true pulses */
}

// ====[모드 동작 함수] ====
void FTM0_CH1_PWM (int i){      // PWM 동작 함수 (밝기 조절)
  FTM0->CONTROLS[1].CnV = i;    //8000~0 duty
  FTM0->SC|=FTM_SC_CLKS(3);
}

// ====[모드 0 동작 함수: 조도센서 -> LED 밝기 자동 조절 (주변이 밝으면 LED 어두워짐)] ====
void do_mode_0(void) {
    volatile  uint32_t adcResultInMv=0;	/*< ADC0 Result in miliVolts */
    volatile  int D=0;
    // 1. 조도 센서(PTC15 = ADC0_SE13) 전압 측정
    convertAdcChan(13);
    while (adc_complete() == 0) {}
    adcResultInMv = read_adc_chx();

    // 2. 측정 전압을 PWM CnV 값으로 변환 (주변이 밝을수록 D 증가 -> LED 어두워짐)
    if (adcResultInMv <= 1430) D = 0;
    else if (adcResultInMv >= 4670) D = 7999;
    else D = (adcResultInMv - 1430) * 8000 / (4670 - 1430);

    // 3. LED 밝기 적용
    FTM0_CH1_PWM(D);
}

// ====[모드 1 동작 함수: 가변저항 -> LED 밝기 수동 조절] ====
void do_mode_1(void) {
    volatile  uint32_t adcResultInMv=0;
    volatile  int D=0;
    // 1. 가변저항(PTC14 = ADC0_SE12) 전압 측정
    convertAdcChan(12);
    while (adc_complete() == 0) {}
    adcResultInMv = read_adc_chx();

    // 2. 측정 전압을 PWM CnV 값으로 변환
    if (adcResultInMv <= 1430) D = 0;
    else if (adcResultInMv >= 4670) D = 7999;
    else D = (adcResultInMv - 1430) * 8000 / (4670 - 1430);

    // 3. LED 밝기 적용
    FTM0_CH1_PWM(D);
}

// ====[전역 변수: PORTC 핸들러와 Seg_out 등에서 쓰므로 사용하는 함수보다 먼저 선언] ====
unsigned int Num_time = 0;         // 카운팅하는 총 시간 (단위: 초)
unsigned int timer_running = 0;    // 타이머 실행 중 플래그 (모드 3, 모드가 넘어가도 계속 동작)
unsigned int sw_time = 0;          // 모드 2 스톱워치 시간 (단위: 초)
unsigned int sw_running = 0;       // 모드 2 스톱워치 실행 플래그
unsigned int led_off = 0;          // 타이머 종료 후 LED 소등 플래그 (SW1으로 모드 변경 시 해제)
unsigned int timer_setting = 0;    // 모드 3 타이머 설정 상태 플래그 (SW5로 진입/완료)
unsigned int sel_digit = 0;        // 설정 중 선택된 자릿수 (0:분10, 1:분1, 2:초10, 3:초1 = FND_SEL 1~4)
unsigned int blink_off = 0;        // 선택 자릿수 점멸 상태 (1이면 소등, 0.5초마다 토글)
const unsigned int digit_weight[4] = {600, 60, 10, 1};  // 각 자릿수가 Num_time(초)에 기여하는 가중치
const unsigned int digit_limit[4]  = {10, 10, 6, 10};   // 각 자릿수 범위 (초 10의 자리는 0~5)
unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE}; // 0~9 number
unsigned int FND_SEL[6]={0x0100,0x0200,0x0400,0x0800,0x1000,0x2000}; //6개 세그먼트
unsigned int j = 0; /*FND select pin index */
unsigned int mode_number = 0;  // 현재 모드 (0~3)

// ====[PORTC 버튼 인터럽트 핸들러 : 스위치 입력] ====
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
    case 1:  // SW1 (모드 변환)
      mode_number = (mode_number + 1) % 4;  // 모드 변경 (0->1->2->3->0)
      led_off = 0;                          // 타이머 종료 후 소등 상태 해제
      break;
    case 2:  // SW2 (모드 2: 스톱워치 시작/정지, 모드 3: 설정 중 자릿수 이동
      if (mode_number == 2) {
        sw_running = !sw_running;
      } else if (mode_number == 3 && timer_setting) {
        sel_digit = (sel_digit + 1) % 4;
        blink_off = 0;  // 이동 직후에는 숫자가 보이도록
      }
      break;
    case 3:  // SW3 (모드 2: 스톱워치 리셋, 모드 3: 설정 중 선택 자릿수 +1)
      if (mode_number == 2) {
        sw_time = 0;
        sw_running = 0;
      } else if (mode_number == 3 && timer_setting) {
        unsigned int w = digit_weight[sel_digit];
        unsigned int cur = (Num_time / w) % digit_limit[sel_digit];
        if (cur + 1 >= digit_limit[sel_digit]) Num_time -= cur * w;  // 최대값 -> 0으로 순환
        else Num_time += w;
      }
      break;
    case 4:  // SW4 (모드 3: 설정 중 선택 자릿수 -1)
      if (mode_number == 3 && timer_setting) {
        unsigned int w = digit_weight[sel_digit];
        unsigned int cur = (Num_time / w) % digit_limit[sel_digit];
        if (cur == 0) Num_time += (digit_limit[sel_digit] - 1) * w;  // 0 -> 최대값으로 순환
        else Num_time -= w;
      }
      break;
    case 5:  // SW5 (모드 3: 타이머 설정 시작 / 설정 완료 후 카운트다운 시작)
      if (mode_number == 3) {
        if (!timer_setting) {
          timer_setting = 1;   // 설정 상태 진입 (진행 중이던 카운트다운은 일시 정지)
          timer_running = 0;
          sel_digit = 0;
          blink_off = 0;
        } else {
          timer_setting = 0;   // 설정 완료: 숫자 확정
          if (Num_time > 0) {
            timer_running = 1; // 이후 모드가 넘어가도 백그라운드로 카운트다운
          }
        }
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

// ====[세그먼트 출력] ====
void Seg_out(void) {
  unsigned int k = j++;
  if (j >= 6) j = 0;
  
  PTD->PCOR = 0x3FFE;  // 잔상 제거: 세그먼트(1~7) + 자리선택(8~13) clear (기존 0xfff는 PTD12,13 누락). DP(14)는 유지
  
  unsigned int disp_time = (mode_number == 2) ? sw_time : Num_time;  // 모드 2: 스톱워치, 그 외: 타이머 남은 시간
  int num_MM = disp_time / 60;  // 분
  int num_SS = disp_time % 60;  // 초
  
  PTD->PSOR = FND_SEL[k];
  
  // 설정 중 선택된 자릿수는 점멸 구간에 숫자를 출력하지 않음
  if (mode_number == 3 && timer_setting && blink_off && k == sel_digit) return;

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

// ====[타이머 헨들러 채널 0  : 1초, 스위치 ] ====
int lpit0_ch0_flag_counter = 0;    // LPIT0 타이머 카운터
void LPIT0_Ch0_IRQHandler (void) {
  lpit0_ch0_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF0_MASK;
  
  // 모드와 무관하게 항상: 모드 3에서 설정한 타이머 카운트다운
  if (timer_running) {
    if (Num_time > 0) {
      Num_time -= 1;
    }
    if (Num_time == 0) {
      // 타이머 종료(0 도달 즉시): LED 소등 + 부저 울림
      timer_running = 0;
      led_off = 1;
      FTM0_CH1_PWM(8000);   // CnV > MOD(7999) => 항상 소등
      PTC->PCOR = (1 << PTC_buzzer);

      // 약 0.5초 동안 부저 울림 (한 사이클 약 0.15ms x 3000)
      for (int i = 0; i < 3000; i++) {
        PTC->PSOR = (1 << PTC_buzzer);  // 부저 ON
        for (volatile int d = 0; d < 1000; d++);  // 간단한 딜레이
        PTC->PCOR = (1 << PTC_buzzer);  // 부저 OFF
        for (volatile int d = 0; d < 1000; d++);  // 간단한 딜레이
      }
    }
  }

  // 모드 2 일때의 동작: 스톱워치 (카운트업)
  if (mode_number == 2) {
    
    if (sw_running) {
      sw_time = (sw_time + 1) % 3600;
    }
}
}

// ====[타이머 헨들러 채널 1  : 세그먼트 출력] ====
int lpit0_ch1_flag_counter = 0;    // LPIT0 CH1 타이머 카운터
unsigned int dp_counter = 0;       // DP 토글 카운터 (Ch1 10ms 단위, 50회 = 0.5초)

void LPIT0_Ch1_IRQHandler (void) {
  lpit0_ch1_flag_counter++;
  LPIT0->MSR = LPIT_MSR_TIF1_MASK;  
  // DP 토글 (0.5초 주기 = 50 × 10ms)
  dp_counter++;
  if (dp_counter >= 50) {
    dp_counter = 0;
    PTD->PTOR |= (1 << PTD_FND_DP);  // 하드웨어 토글
    blink_off = !blink_off;          // 설정 중 선택 자릿수 점멸
  }

  // LED 밝기 갱신 (10ms 주기). 모드 2,3에서는 직전 조명 동작을 유지
  if (led_off) {
    FTM0_CH1_PWM(8000);   // 타이머 종료 후 소등 유지
  } else if (mode_number == 0) {
    do_mode_0();
  } else if (mode_number == 1) {
    do_mode_1();
  }

  // 세그먼트 출력 (약 100Hz로 갱신)
  Seg_out();
}





int main(void){
 // [시스템 기본 초기화]
   WDOG_disable();         // 시스템 기본 초기화 1
   SOSC_init_8MHz();       // 시스템 기본 초기화 2
   SPLL_init_160MHz();     // 시스템 기본 초기화 3
   NormalRUNmode_80MHz();  // 시스템 기본 초기화 4
 // [모듈별 초기화]
   PORT_init();            // 포트 핀 정의
   FTM_init();             // PWM 관련 초기화
   ADC_init();             // ADC 관련 초기화
   NVIC_init_IRQs();       // 타이머 & 버튼 인터럽트 관련 초기화
   LPIT0_init(1.0, 0.01);  // 채널 0: 1초, 채널 1: 10ms (세그먼트 스위프)

   // 메인 루프: 순수하게 타이머 역할만 수행
   // 모든 버튼 처리는 PORTC_IRQHandler에서 인터럽트로 처리됨
   while(1) {
     // 아무것도 하지 않음 - 모든 작업은 인터럽트로 처리됨
   }
}
