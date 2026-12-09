/* 동작모드 0: 주변 조도에 따른 LED 조명 밝기 자동 조절 모드(주변이 밝으면 조명 어두워짐)
[사용된 코드]
- ex8-3 :  ADC값에 따라 변하는 LED 밝기 코드
- ex8-0 : LPIT0의 ch0,ch1를 이용한 1[s]주기 생성

ADC값에 따라 변하는 LED 밝기
※Hint
CnV 레지스터를 통해 CnV값 
(PWM의 Duty Cycle)을 조정가능
ADC 값을 읽어와서 CnV값으로 출력
*/ 

/* [기타 메모]
사실... 나는 어느 모듈들의 초기화 함수의 진정한 의미를 모든다. 
인터럽트 타이머를 쓰려면 어느 초기화 코드를 어떤 루틴으로 초기화 해야하는지 파악하지 못했다.
일단, 코드를 복사 붙여넣기 하고, "무슨 주제 관련 초기화 n"으로 라벨링 하자.
이후 각 모드별 동작 코드를 따로따로 만들고 총 4개 모드를 취압한 후, 중복되는 함수들은 병합 혹은 헤더파일화 하자.
각 초기화 함수들이 어떤 기능을 하는지는 마프설 시험 준비를 할 수 있는 시간에 하자.
*/
#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// [입출력 핀 정의] mode0
                          //사용 모듈 이름      | 입출력 기타 특이사항  | 사용 Function 등 세부사항
// =================[PTC]=================   |
# define  PTC_LS    15   //조도센서.           | 입력(함수로 설정 X)   | 조도센서, 보드 특성 상 함수 내에 쓸 일은 없지만, 중복 사용을 피하기 위해 기입함
// =================[PTD]================    |
# define  PTD_LED   16   //외부 보드 LED.      | 출력                | FTM0_CH1_PWM

void PORT_init (void){ // 포트 핀 정의
  PCC->PCCn[PCC_PORTD_INDEX ]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTD */
  PORTD->PCR[PTD_LED]|=PORT_PCR_MUX(2);            		
}
void WDOG_disable (void){       // 시스템 기본 초기화 1 
  WDOG->CNT=0xD928C520;     /* Unlock watchdog       */
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value   */
  WDOG->CS = 0x00002100;    /* Disable watchdog       */
}
void FTM_init (void){           // PWM관련 초기화 1

	//FTM0 clocking
	PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;		//Ensure clk diabled for config
	PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010)		//Clocksrc=1, 8MHz SIRCDIV1_CLK
								| PCC_PCCn_CGC_MASK;		//Enable clock for FTM regs

//FTM0 Initialization
	FTM0->SC = FTM_SC_PWMEN1_MASK							//Enable PWM channel 1output
				|FTM_SC_PS(0);								//TOIE(timer overflow Interrupt Ena) = 0 (deafault)
															//CPWMS(Center aligned PWM Select) =0 (default, up count)
															/* CLKS (Clock source) = 0 (default, no clock; FTM disabled) 	*/
															/* PS (Prescaler factor) = 0. Prescaler = 1 					*/

	FTM0->MOD = 8000-1;									//FTM0 counter final value (used for PWM mode)
															// FTM0 Period = MOD-CNTIN+0x0001~=8000 ctr clks=4ms
															//8Mhz /1 =8MHz
	FTM0->CNTIN = FTM_CNTIN_INIT(0);


	FTM0->CONTROLS[1].CnSC |=FTM_CnSC_MSB_MASK;
	FTM0->CONTROLS[1].CnSC |=FTM_CnSC_ELSA_MASK;			/* FTM0 ch1: edge-aligned PWM, low true pulses 		*/
															/* CHIE (Chan Interrupt Ena) = 0 (default) 			*/
															/* MSB:MSA (chan Mode Select)=0b10, Edge Align PWM		*/
															/* ELSB:ELSA (chan Edge/Level Select)=0b10, low true 	*/

}

void FTM0_CH1_PWM (int i){      // PWM 동작 함수 (밝기 조절)
	FTM0->CONTROLS[1].CnV = i;//8000~0 duty; ex(7200=> Duty 0.1 / 800=>Duty 0.9)
	//start FTM0 counter with clk source = external clock (SOSCDIV1_CLK)
	FTM0->SC|=FTM_SC_CLKS(3);
}



void NVIC_init_IRQs(void){        //타이머 관련 초기화 1

	/*LPIT ch0 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (48 % 32);
	S32_NVIC->ISER[1] |= 1 << (48 % 32);
	S32_NVIC->IP[48] = 0xA0;
}

void LPIT0_init(void){            //타이머 관련 초기화 2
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
	LPIT0->MIER = 0x01;  /* TIE0=1: Timer Interrupt Enabled fot Chan 0,1 */

	LPIT0->TMR[0].TVAL = 400000;        /* Chan 0 Timeout period: 400K clocks = 10ms (LPIT 클록 40MHz) */
  LPIT0->TMR[0].TCTRL = 0x00000001;
	  	  	  	  	  	  	  	  /* T_EN=1: Timer channel is enabled */
	                              /* CHAIN=0: channel chaining is disabled */
	                              /* MODE=0: 32 periodic counter mode */
	                              /* TSOT=0: Timer decrements immediately based on restart */
	                              /* TSOI=0: Timer does not stop after timeout */
	                              /* TROT=0 Timer will not reload on trigger */
	                              /* TRG_SRC=0: External trigger soruce */
	                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

// ====[모드 동작 함수] ====
void do_mode_0(void) {// 나중에 모드 1 동작 함수
    volatile  uint32_t adcResultInMv=0;	/*< ADC0 Result in miliVolts */
    volatile  int D=0;
      // 1. 조도 센서(PTC15 = ADC0_SE13) 전압 측정
    convertAdcChan(13);
    while (adc_complete() == 0) {}
    adcResultInMv = read_adc_chx();

    // 2. 측정 전압을 PWM CnV 값으로 변환 (주변이 밝을수록 D 증가 -> LED 어두워짐)
    // [이 밝기 변환 로직을 좀 더 선형적으로 바꾸고 싶어. 이건 너무 비선형적이야.]
    D = (uint32_t)(adcResultInMv * 1.6);
    if (adcResultInMv <= 1430) D = 0;
    else if (adcResultInMv >= 4670) D = 7999;
    else D = (adcResultInMv - 1430) * 8000 / (4670 - 1430);

    // 3. LED 밝기 적용
    FTM0_CH1_PWM(D);  
}

// ====[헨들러 함수] ====
int lpit0_ch0_flag_counter = 0;   //타이머 인터럽트 관련 헨들러에 필요 < LPIT0 timeout counter>

void LPIT0_Ch0_IRQHandler (void){ //타이머 인터럽트 관련 헨들러
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  /* Clear LPIT0 timer flag 0 */
	lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */

  
  do_mode_0();
}

int main(void)
{

  
  // [시스템 기본 초기화]
    WDOG_disable();         // 시스템 기본 초기화 1
    SOSC_init_8MHz();       // 시스템 기본 초기화 2
    SPLL_init_160MHz();     // 시스템 기본 초기화 3
    NormalRUNmode_80MHz();  // 시스템 기본 초기화 4
  // [모듈별 초기화]
    PORT_init();            // 포트 핀 정의
    FTM_init();             // PWM 관련 초기화 1
    ADC_init();             // ADC 관련 초기화 1
    NVIC_init_IRQs();       // 타이머 인터럽트 관련 초기화 1
    LPIT0_init();      // 타이머 인터럽트 관련 초기화 2 (10,000us = 10ms 주기 설정)
  
  
	  for(;;)
	  {

	  }

}
