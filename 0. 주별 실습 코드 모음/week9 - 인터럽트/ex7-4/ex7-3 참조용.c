/*
실습#3. 5개외부인터럽트를통해
1~3은 Add(+1, +2, +3), 4는 Multiply(x2), 5는 Divide(÷2) 카운터 구현
<16:39> 정상작동 확인
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

//핀 번호 디파인
# define SW1 11
# define SW2 8
# define SW3 9
# define SW4 3
# define SW5 7

int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */
unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE};
unsigned int FND_SEL[4]={0x0100,0x0200,0x0400,0x0800};
unsigned int j=0; /*FND select pin index */
unsigned int num=0,num0=0,num1=0,num2=0,num3=0;
/*num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000'*/
unsigned int External_PIN=0; /* External_PIN:SW External input Assignment */
unsigned int Dtime = 0; /* Delay Time Setting Variable*/

void PORT_init (void){
	 //PORTC,D Data Clock Set
	PCC->PCCn[PCC_PORTC_INDEX]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTC */
	PCC->PCCn[PCC_PORTD_INDEX]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTD */

	//PortC,D Data Direction Set
	PTC->PDDR &= ~(1<<SW1);		/* Port C11 Port Input set, value '0'*/
  PTC->PDDR &= ~(1<<SW2);		/* Port C8 Port Input set, value '0'*/
  PTC->PDDR &= ~(1<<SW3);		/* Port C8 Port Input set, value '0'*/
  PTC->PDDR &= ~(1<<SW4);		/* Port C8 Port Input set, value '0'*/
  PTC->PDDR &= ~(1<<SW5);		/* Port C8 Port Input set, value '0'*/
  
  
	PTD->PDDR |= 1<<1|1<<2|1<<3|1<<4|1<<5|1<<6|1<<7 		/* Port D1~7:  FND Data Direction = output */
              |1<<8|1<<9|1<<10|1<<11; /*FND Select Direction */

   /* 
   * [포트C 11번 핀 인터럽트 설정]
   * 16번 쉬프트(<<16) : 인터럽트 설정 구역(IRQC)이 16~19번 비트이기 때문
   * 값 10 입력       : 데이터시트 상 1010(2)은 '하강 에지(Falling-edge)' 동작을 의미*/
  
	// PORTC_n pin GPIO and Falling-edge Set
    PORTC->PCR[SW1] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
    PORTC->PCR[SW1] |=(10<<16);  // 11번 스위치가 눌리면 하강엣지에서 인터럽트를 발생시켜라 (하강 에지 감지 모드)
   
    PORTC->PCR[SW2] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
    PORTC->PCR[SW2] |=(10<<16);  // Port C12 IRQC : interrupt on Falling-edge 
    
    PORTC->PCR[SW3] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
    PORTC->PCR[SW3] |=(10<<16);  // Port C12 IRQC : interrupt on Falling-edge 
    
    PORTC->PCR[SW4] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
    PORTC->PCR[SW4] |=(10<<16);  // Port C12 IRQC : interrupt on Falling-edge 

    PORTC->PCR[SW5] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
    PORTC->PCR[SW5] |=(10<<16);  // Port C12 IRQC : interrupt on Falling-edge 

	//PORTD FND Control Pin PCR Set, PTD1~PTD7:FND_DATA Control , PTD8~PTD11:FND_Select Control
	  PORTD->PCR[1]  = PORT_PCR_MUX(1);	/* Port D1: MUX = GPIO  */
	  PORTD->PCR[2]  = PORT_PCR_MUX(1);	/* Port D2: MUX = GPIO  */
	  PORTD->PCR[3]  = PORT_PCR_MUX(1);	/* Port D3: MUX = GPIO  */
	  PORTD->PCR[4]  = PORT_PCR_MUX(1);	/* Port D4: MUX = GPIO  */
	  PORTD->PCR[5]  = PORT_PCR_MUX(1);	/* Port D5: MUX = GPIO  */
	  PORTD->PCR[6]  = PORT_PCR_MUX(1);	/* Port D6: MUX = GPIO  */
	  PORTD->PCR[7]  = PORT_PCR_MUX(1); 	/* Port D7: MUX = GPIO */

	  PORTD->PCR[8]   = PORT_PCR_MUX(1); 	/* Port D8: MUX = GPIO */
	  PORTD->PCR[9]   = PORT_PCR_MUX(1); 	/* Port D9: MUX = GPIO */
	  PORTD->PCR[10]  = PORT_PCR_MUX(1); 	/* Port D10: MUX = GPIO */
	  PORTD->PCR[11]  = PORT_PCR_MUX(1); 	/* Port D11: MUX = GPIO */
}

void WDOG_disable (void){
  WDOG->CNT=0xD928C520;     /* Unlock watchdog 		*/
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;    /* Disable watchdog 		*/
}

void LPIT0_init (uint32_t delay){
   uint32_t timeout;
   /*!
    * LPIT Clocking:
    * ==============================
    */
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

  /*!
   * LPIT Initialization:
   */
  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;    /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout=delay* 40000;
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

void delay_ms (volatile int ms){
   LPIT0_init(ms);           /* Initialize PIT0 for 1 second timeout  */
   while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void NVIC_init_IRQs(void){
	S32_NVIC->ICPR[1] |= 1<<(61%32); // Clear any pending IRQ61 대기 중인 인터럽트를 취소(지우는)하는 레지스터. 오작동 방지
	S32_NVIC->ISER[1] |= 1<<(61%32); // Enable IRQ61 인터럽트를 활성화(허용)하는 레지스터. 61번 인터럽트가 켜지면 PORTC_IRQHandler(void)가 강제 호출됨
	S32_NVIC->IP[61] =0xB0; //인터럽트의 우선순위를 정하는 레지스터. 0xB0=1011 0000. 즉, 상위 4개 비트인 주 우선순위 공간의 11번
}

void PORTC_IRQHandler(void){

	//PORTC_Interrupt State Flag Register Read
  /*
  PORTC에 있는 32개의 핀 중 "어떤 핀이 인터럽트를 발생시켰는지" 기록해 둔다.
  왜 검사할까? 
  61번 인터럽트(PORTC_IRQHandler)는 PORTC의 0번 핀부터 31번 핀까지 중 아무 핀에서나 인터럽트가 터져도 무조건 이 함수 하나로 모이기 때문.
	*/
  if((PORTC->ISFR & (1<<SW1)) != 0){ //11번 입력핀인 스위치가 눌리면, 확장_핀 값 = 1
		External_PIN=1;	}
  if((PORTC->ISFR & (1<<SW2)) != 0){ //8번 입력핀인 스위치가 눌리면, 확장_핀 값 = 2
		External_PIN=2;	}
  if((PORTC->ISFR & (1<<SW3)) != 0){ //이하 각주 생략
		External_PIN=3;	}
  if((PORTC->ISFR & (1<<SW4)) != 0){ 
		External_PIN=4;	}
  if((PORTC->ISFR & (1<<SW5)) != 0){ 
		External_PIN=5;	}

	// External input Check Behavior Assignment
  // 여기서 눌려진 스위치의 종류에 따라 다른 작업을 한다.
	switch (External_PIN){
		case 1: //더하기 1
      if((num < 9999)&&(num >= 0)){num += 1;} //언더오버플로우 방지
			External_PIN=0;
			break;
    case 2: //더라기 2
      if((num < 9999)&&(num >= 0)){num += 2;} //언더오버플로우 방지
      External_PIN=0;
      break;
    case 3: //더하기 3
      if((num < 9999)&&(num >= 0)){num += 3;} //언더오버플로우 방지
      External_PIN=0;
      break;
    case 4: //곱하기 2
      if((num < 4999)&&(num >= 0)){num *= 2;} //언더오버플로우 방지
      External_PIN=0;
      break;
    case 5: //나누기 2
      if((num < 9999)&&(num >= 0)){num /= 2;} //언더오버플로우 방지
      External_PIN=0;
      break;      
		default:
			break;
	}
    // 작업 이후에는 반드시 인터럽트 플러그를 꺼야한다. Port Control Register ISF bit '1' set
      PORTC->PCR[SW1] |= 0x01000000; 
      PORTC->PCR[SW2] |= 0x01000000;
      PORTC->PCR[SW3] |= 0x01000000; 
      PORTC->PCR[SW4] |= 0x01000000; 
      PORTC->PCR[SW5] |= 0x01000000;
}


int main(void){

	WDOG_disable();/* Disable Watchdog in case it is not done in startup code */
	PORT_init();            /* Configure ports */
	SOSC_init_8MHz();        /* Initialize system oscilator for 8 MHz xtal */
	SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
	NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */
	NVIC_init_IRQs(); /*Interrupt Pending, Endable, Priority Set*/

	Dtime = 500; // Delay Reset Value

	num=0000; // FND Reset Value

	while(1){ /* Loop Start*/

		num3=(num/1000)%10;
		num2=(num/100)%10;
		num1=(num/10)%10;
		num0= num%10;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num3];
	    delay_ms(Dtime/300);
		PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num2];
	    delay_ms(Dtime/300);
   	    PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num1];
	    delay_ms(Dtime/300);
	    PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num0];
	    delay_ms(Dtime/300);
  	    PTD->PCOR = 0xfff;
		j=0;
		}
}
