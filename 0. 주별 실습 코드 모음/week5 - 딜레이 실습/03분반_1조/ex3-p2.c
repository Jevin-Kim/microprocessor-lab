/*
문제 2 : 
입력 : 푸쉬 버튼 5개 출력 ㅣ LED 1개
동작 : 눌러진 푸쉬버튼이 홀수개이면 100ms마다 한번씩 LED 점멸, 짝수개이면 500ms마다 한 번 씩 led 점멸
*/

#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.
#include "clocks_and_modes.h"	//타이머 헤더파일. 함수 구현부가 .c 파일에 있어서 반드시 .h와 .c 모두 풀더 안에 넣어 둬야 한다.

//전역변수
int lpit0_ch0_flag_counter = 0;	/* LPIT0 timeout counter */
int cnt = 0;	//PUSH 버튼 카운트 
void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
	// 2. 입력 : 5개의 푸쉬 버튼 D1~5
		/*
		나는 NXP 내부의 스위치가 아닌, 외부 확장 보드에 있는 풀업식 스위치를 사용했다. 
		그래서 스위치 로직도 풀업 식이다. 눌렀을 때 0, 안 눌렀을 때 1
		*/
		for (int n=1; n<=5; n++) { //for 문을 써서 가독성을 높였다.
				PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
				PTD->PDDR &= ~(1<<n);          		// 0을 써서 입력 방향으로 설정. <&= ~(1<<핀번호) 형태이다.> 암기*/
			}
 
	// 3. 출력 : 1개의 LED (D6)
    PORTD->PCR[6] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<6);          		// 1을 써서 출력 방향으로 설정. 
		PTD->PSOR |= (1<<6);              // 초기 상태를 1로 만들어 LED 끄기 
	
		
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

void fun_flash_LED(int ms, int LED_pin){ //ms초 동안 LED_pin를dmf 점멸시키는 기능 함수
		PTD->PCOR |= (1 << LED_pin);  // LED 켜기 
	delay_ms(ms);		//300ms 지연
		PTD->PSOR |= (1 << LED_pin);  // LED 끄기 
	delay_ms(ms);		//300ms 지연
}


int fun_Detective_Switch(int SW_pin) { 
	/*
	SW_pin이 눌러졌는지를 감시한다. 
	눌러진 상탸이면 1을 리턴하는데, 굳이 void가 아닌, int 리턴형태로 선언한 이유는
	논 인터럽트 방식으로 인해 발생할지도 모르는 딜레이로 인한 오작동을 방지하기 위한 것이다.
	*/
	 if(!(PTD->PDIR & (1 << SW_pin))) {
        return 1; //눌러지면 1
	 }
	else{
				return 0; //안눌러지면 0
		 }
	 }

int tf_holsu (int n1,int n2,int n3,int n4, int n5) {
	/*
	(n1+n2+n3+n4+n5)가 홀수면 1(T), 짝수면 0(F)를 반환한다. 
	메인 루프의 if 문 조건식에 쓰이는 함수이자, fun_Detective_Switch를 호출하는 함수이다.
	다소 스파게티 코드가 된 감이 있지만 가독성 면에서 이득이 있다고 생각하여 별개의 함수로서 분리하였다.
	*/
	int Detective_Switch_nunber = fun_Detective_Switch(n1) + fun_Detective_Switch(n2) + fun_Detective_Switch(n3) +fun_Detective_Switch(n4) + fun_Detective_Switch(n5);
	if (Detective_Switch_nunber%2==1) {
		return 1;
	}
	else {
		return 0;
	}
}
	
int main(void) {	
	WDOG_disable(); //워치독 강제 리셋 방지
	
	//시스템 클럭 초기화
	SOSC_init_8MHz();      
  SPLL_init_160MHz();    
  NormalRUNmode_80MHz();
	
  PORT_init(); //포트 초기화 실행
	
		while(1){
			if(tf_holsu(1,2,3,4,5)) { 
				fun_flash_LED(100, 6); //홀수이면 100ms
			}
			else
				fun_flash_LED(500, 6); //짝수이면 500ms
		}

    return 0;
}