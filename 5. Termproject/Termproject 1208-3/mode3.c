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
# define  PTC_SW5      6      //스위치 5                  | 입력(함수로 설정 X)       | 초 증가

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
  // ===============PORTE SEGMENT=====================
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
  //세그먼트 PD 
   PTD->PDDR |=1<<PTD_FND_DP;       
   PORTD->PCR[PTD_FND_DP] = PORT_PCR_MUX(1);

}

void NVIC_init_IRQs(void){  // 타이머 인터럽트 관련 초기화 1
	/*LPIT ch0 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (48 % 32);
	S32_NVIC->ISER[1] |= 1 << (48 % 32);
	S32_NVIC->IP[48] = 0x00;
	/*LPIT ch1 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (49 % 32);
	S32_NVIC->ISER[1] |= 1 << (49 % 32);
	S32_NVIC->IP[49] = 0x0B;
}

void LPIT0_init(){          // 타이머 인터럽트 관련 초기화 2 (10,000us = 10ms 주기 설정)

   /*!
    * LPIT Clocking:
    * ==============================
    */
	PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
	PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs 		*/
	  /*!
	   * LPIT Initialization:
	   */
	LPIT0->MCR = 0x00000001;  /* DBG_EN-0: Timer chans stop in Debug mode */
	                              	  	  /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
	                              	  	  /* SW_RST=0: SW reset does not reset timer chans, regs */
	                              	  	  /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */
	LPIT0->MIER = 0x03;  /* TIE0=1: Timer Interrupt Enabled fot Chan 0,1 */

	LPIT0->TMR[0].TVAL = 40000000;      /* Chan 0 Timeout period: 40M clocks */
  LPIT0->TMR[0].TCTRL = 0x00000001;
	  	  	  	  	  	  	  	  /* T_EN=1: Timer channel is enabled */
	                              /* CHAIN=0: channel chaining is disabled */
	                              /* MODE=0: 32 periodic counter mode */
	                              /* TSOT=0: Timer decrements immediately based on restart */
	                              /* TSOI=0: Timer does not stop after timeout */
	                              /* TROT=0 Timer will not reload on trigger */
	                              /* TRG_SRC=0: External trigger soruce */
	                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/

	LPIT0->TMR[1].TVAL = 40000;      /* Chan 1 Timeout period: 40M clocks */
  LPIT0->TMR[1].TCTRL = 0x00000001;
	  	  	  	  	  	  	  	  /* T_EN=1: Timer channel is enabled */
	                              /* CHAIN=0: channel chaining is disabled */
	                              /* MODE=0: 32 periodic counter mode */
	                              /* TSOT=0: Timer decrements immediately based on restart */
	                              /* TSOI=0: Timer does not stop after timeout */
	                              /* TROT=0 Timer will not reload on trigger */
	                              /* TRG_SRC=0: External trigger soruce */
	                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}


// ====[타이머 헨들러] ====
unsigned int Num_time = 0; //카운팅 하는 총 시간 (단위 : 초)
int lpit0_ch1_flag_counter = 0;     /*< LPIT0 timeout counter */
void LPIT0_Ch1_IRQHandler (void){	  // 타이머 헨들러
  
  
	lpit0_ch1_flag_counter++;         /* Increment LPIT1 timeout counter */
	LPIT0->MSR |= LPIT_MSR_TIF1_MASK; /* Clear LPIT0 timer flag 1 */
}
// ====[모드 동작 함수] ====
unsigned int j = 0; /*FND select pin index */
void Seg_out_not_mode3(uint32_t number)	{ //
  unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE}; // 0~9 number. 이 함수밖에 안쓴다. 굳이 전역으로 만들 필요는 없을 듯
  unsigned int FND_SEL[6]={0x0100,0x0200,0x0400,0x0800,0x1000,0x2000}; //6개 세그먼트로 확장
  unsigned int k; //불을 켤 세그먼트 자릿수. 
	 /*
  세그먼트 : ab:cd:fg
  ab : 분
  cd : 초
  fg : 현재 모드 숫자

  모드 0,1,2일땐 
  ab:cd에 남은 시간 (타이머)

  모드 3 일 땐, 
  ab:cd : 현재 타이머 설정.
  버튼 1 : 분 증가
  버튼 2 : 분 감소
  버튼 3 : 초 증가
  버튼 4 : 분 증가
  */
  //출력할 세그먼트 자릿수
	k = j++;
  if (j >= 6) j = 0; 
	PTD->PCOR = 0xfff;    // 잔상 제거 : 모두 다 끈다.

	//카운팅된 Num_time을 60으로 나눈다. 몫은 분. 나머지는 초이다.
  int num_MM = Num_time/60; //분
  int num_SS = Num_time%60; //초
	PTD->PSOR = FND_SEL[k];  //딱히, 이걸 스위치 문에 넣을 이유를 못 찿겠음

  switch(k)
  {
		case 0: // a: 분 10의 자리
      PTD->PSOR = FND_DATA[num_MM / 10]; 
			break;
		case 1: // b: 분 1의 자리
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num_MM % 10];
			break;
		case 2: // c: 초 10의 자리
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num_SS / 10];
			break;
		case 3: // d: 초 1의 자리
			PTD->PSOR = FND_SEL[k];
      FND_DATA[num_SS % 10];
			break;
    case 4: // f: 모드 10의 자리 (보통 0)
      PTD->PSOR = FND_SEL[k];
      //FND_DATA[?];
      break;
    case 5: // g: 모드 1의 자리 (0~3)
      PTD->PSOR = FND_SEL[k];
      //FND_DATA[?];
      break;

  }
}


// ====[헨들러 함수] ====
int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */
void LPIT0_Ch0_IRQHandler (void){   //타이머 인터럽트 
  lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  /* Clear LPIT0 timer flag 0 */
	if (Num_time <= 3600){ //초가 60분 = 3600초 이하면
    Num_time += 1 ;  //시간을 1 초 추가한다.
  }else{ //초가 60분 = 3600초 이상이면 오버플로우. 0으로 초기화
    Num_time = 0 ;  //시간 초기화
  }
  
  /*
  [코드 추가 필요 PTD_FND_DP 토글]
  */
  // 이 코드 위에 저 플러그 코드 두개를 선행해야 오류가 안남. 저 코드 두 개를 밑에 넣으면 2씩 올라감 (이유는 모르겠음 뭔가 하드웨어적인 오류인 듯)
}

int main(void){
 // [시스템 기본 초기화]
   WDOG_disable();         // 시스템 기본 초기화 1
   SOSC_init_8MHz();       // 시스템 기본 초기화 2
   SPLL_init_160MHz();     // 시스템 기본 초기화 3
   NormalRUNmode_80MHz();  // 시스템 기본 초기화 4
 // [모듈별 초기화]
   PORT_init();            // 포트 핀 정의
   NVIC_init_IRQs();       // 타이머 인터럽트 관련 초기화 1
   LPIT0_init();           // 타이머 인터럽트 관련 초기화 2 (10,000us = 10ms 주기 설정)

   while(1);
}
