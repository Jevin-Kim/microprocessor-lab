/*
1. 구현 대상: 자동/수동/타이머 설정이 가능한 스마트 LED조명 

2. 입출력 장치 
- 입력장치: CdS 조도센서, 전위차계, 푸시 버튼 
- 출력장치: LED(MCU 보드 내장 LED), 7-SEGMENT, 부저

3. 상세 동작 - 푸시 버튼 스위치로 동작모드 변경 
* 동작모드 0: 주변 조도에 따른 LED 조명 밝기 자동 조절 모드(주변이 밝으면 조명 어두워짐) 
* 동작모드 1: 로터리스위치(전위차계)로 LED 조명 밝기 수동 조절 모드 
* 동작모드 2: 사용자 정의 조명 모드 
* 동작모드 3: 타이머 설정 모드(분 단위 시간 7-SEGMENT에 표시, LED 조명은 앞서 설정된 동작) 
*/



#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// =================[상수 선언 부]=================
//    가독성과 유지보수를 위해서 특정 숫자에 상수형태를 채택했다.          
// 1. 핀 번호 선언
//    1-1. PTC 
      
//    1-2. PTD
      #define PTD_FTM0CH1  16 //FTM0CH1에 사용
      
// 2. 모드
      #define MODE_cnt  3 //현재 선언된 실질적 모드의 개수, 나중에 모드 전환 토글에 사용된다.
      #define MODE0     0 // 동작모드 0: 주변 조도에 따른 LED 조명 밝기 자동 조절 모드(주변이 밝으면 조명 어두워짐) 
      #define MODE1     1 // 동작모드 1: 로터리스위치(전위차계)로 LED 조명 밝기 수동 조절 모드 
      #define MODE2     0 // 동작모드 2: 사용자 정의 조명 모드... 는 딱히 사용하지 않는다. 이것은 모드라기 보다는 상시 기능이므로 모드 토글할 필요가 없다.
      #define MODE3     2 // 동작모드 3: 타이머 설정 모드(분 단위 시간 7-SEGMENT에 표시, LED 조명은 앞서 설정된 동작)


int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */

void PORT_init (void){// 포트 선언 
  PCC->PCCn[PCC_PORTD_INDEX ]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTD */
  PORTD->PCR[PTD_FTM0CH1]|=PORT_PCR_MUX(2);           		/* Port D16: MUX = ALT2, FTM0CH1 */
}
void LPIT0_init (uint32_t delay){ //타이머 관련 레지스터 초기화
   uint32_t timeout;

	/*!
	    * LPIT Clocking:
	    * ==============================
	    */
	  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK) */
	  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

	  /*!
	   * LPIT Initialization:
	   */
	  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
	                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
	                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
	                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout=delay* 40;
  LPIT0->TMR[0].TVAL = timeout;      /* Chan 0 Timeout period: 40M clocks */
  LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                                     /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_us (volatile int us){ //us 만큼 딜레이 구현... 이거 필요한가?
   LPIT0_init(us);           /* Initialize PIT0 for 1 second timeout  */
   while (0 == (LPIT0->MSR & LPIT_MSR_TIF0_MASK)) {} /* Wait for LPIT0 CH0 Flag */
               lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
               LPIT0->MSR |= LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void FTM_init (void){             //이게 무슨 레지스터더라...?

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

void FTM0_CH1_PWM (int i){//uint32_t i){
	FTM0->CONTROLS[1].CnV = i;//8000~0 duty; ex(7200=> Duty 0.1 / 800=>Duty 0.9)
	//start FTM0 counter with clk source = external clock (SOSCDIV1_CLK)
	FTM0->SC|=FTM_SC_CLKS(3);
}



int main(void){//메인
 //초기화
	uint32_t adcResultInMv=0;	/*< ADC0 Result in miliVolts */
	int D=0;
  SOSC_init_8MHz();      /* Initialize system oscillator for 8 MHz xtal */
  SPLL_init_160MHz();    /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
  NormalRUNmode_80MHz(); /* Init clocks: 80 MHz SPLL & core, 40 MHz bus, 20 MHz flash */
  FTM_init();
  ADC_init();            /* Init ADC resolution 12 bit			*/
  PORT_init();           /* Configure ports */

  int mode; //동작 모드 변수. <--------------------나중에 전역변수로 올려야 할 수 있음
	  while(1){// 메인 루프. ADC 값에 따라 모드를 토글한다. 
      convertAdcChan(13);                   /* Convert Channel AD13 */
      while(adc_complete()==0){}            /* Wait for conversion complete flag 	*/
      adcResultInMv = read_adc_chx();       /* Get channel's conversion results in mv */

      if (adcResultInMv < 500) { // cds의 최대 전압은 5.000V 이다. 지금 cds의 라벨링 숫자에 따라 모드 변환을 하고 싶으므로...  500단위로 if문을 설계하면 된다.        
        mode = MODE0;
      }
      else if (adcResultInMv < 1000) { 
        mode = MODE1;    
      }
      else if (adcResultInMv < 1500) { //MODE2;는 의도적으로 누락되었다.
        mode = MODE2;    
      }
      else if (adcResultInMv >1250) {       
        mode = MODE3;  	      
      }
      else { //예외처리. 선언된 모드 외의 숫자를 가르키면 무조건 MODE 1
        PTD->PSOR |= 1<<0 | 1<<15 | 1<<16; /* Turn off all LEDs */
      }
  }
  //모드에 따른 나머지 기능들은 가능하다면 인터럽트로 출력하려 한다. 

}
