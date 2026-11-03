/*
문제 1 : 
입력 : 푸쉬 버튼 1개 출력 ㅣ LED 2ro
동작 : 푸쉬버튼 눌러지면 300ms마다 한 번 씩 LED1-2를 완전 점멸하고, 눌러지지 않으면 600ms마다 한번 점멸 교대하라
*/

#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.
#include "clocks_and_modes.h"	//타이머 헤더파일. 함수 구현부가 .c 파일에 있어서 반드시 .h와 .c 모두 풀더 안에 넣어 둬야 한다.

int lpit0_ch0_flag_counter = 0;	/* LPIT0 timeout counter */

void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
	// 2. 입력 : 1개의 푸쉬 버튼 D1
			/*
			나는 NXP 내부의 스위치가 아닌, 외부 확장 보드에 있는 풀업식 스위치를 사용했다. 
			그래서 스위치 로직도 풀업 식이다. 눌렀을 때 0, 안 눌렀을 때 1
			*/

    PORTD->PCR[1] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
		PTD->PDDR &= ~(1<<1);          		// 0을 써서 입력 방향으로 설정. 

	// 3. 출력 : 2개의 LED (D2,3)
	for (int n=2; n<=3; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<n);          		// 1을 써서 출력 방향으로 설정. 
		PTD->PSOR |= (1<<n);              // 초기 상태를 1로 만들어 LED 끄기 
	}		
		
}


void WDOG_disable (void)
{
  WDOG->CNT = 0xD928C520;	/* Unlock watchdog 		*/
  WDOG->TOVAL = 0x0000FFFF;	/* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;	/* Disable watchdog 		*/
}

void LPIT0_init (uint32_t delay)
{
  uint32_t timeout;
   /*!
    * LPIT Clocking:
    * ==============================
    */
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);	/* Clock Src = 6 (SPLL2_DIV2_CLK)*/
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;	/* Enable clk to LPIT0 regs       */

  /*!
   * LPIT Initialization:
   */
  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;	/* DBG_EN-0: Timer chans stop in Debug mode */
                                      /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                      /* SW_RST=0: SW reset does not reset timer chans, regs */
                                      /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout = delay*40000;
	
  LPIT0->TMR[0].TVAL = timeout;	/* Chan 0 Timeout period: 40M clocks */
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

void delay_ms (volatile int ms)
{
  LPIT0_init(ms);	/* Initialize PIT0 for 1 second timeout  */
  while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) /* Wait for LPIT0 CH0 Flag */
  lpit0_ch0_flag_counter++;	/* Increment LPIT0 timeout counter */
  LPIT0->MSR |= LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void fun_PUSH_300ms_flash(void){ //눌렀을 때 완전 점멸 기능 구현
  //LED 완전 점등
		PTD->PCOR |= (1 << 2);  
		PTD->PCOR |= (1 << 3); 
	delay_ms(300);		//300ms 지연
	//LED 완전 소등
		PTD->PSOR |= (1<<2);
		PTD->PSOR |= (1<<3);		
	delay_ms(300);		//300ms 지연

}

void fun_NO_PUSH_600ms_flash(void){ //땠을 때 점멸 교대 기능 구현
  //LED 교차 점등 패턴 1
		PTD->PCOR |= (1 << 2);  
		PTD->PSOR |= (1 << 3); 
	delay_ms(600);		//600ms 지연
	//LED 교차 점등 패턴 2
		PTD->PSOR |= (1<<2);
		PTD->PCOR |= (1<<3);		
	delay_ms(600);		//600ms 지연

}

int main(void) {	
	WDOG_disable(); //워치독 강제 리셋 방지
	
	//시스템 클럭 초기화
	SOSC_init_8MHz();      
  SPLL_init_160MHz();    
  NormalRUNmode_80MHz();
	
  PORT_init(); //포트 초기화 실행
	
		while(1){
			if(!(PTD->PDIR & (1 << 1))) { //누르면 완전 점멸
				fun_PUSH_300ms_flash();
			}
			else
				fun_NO_PUSH_600ms_flash(); //안 누르면 교차 점멸
		}

    return 0;
}