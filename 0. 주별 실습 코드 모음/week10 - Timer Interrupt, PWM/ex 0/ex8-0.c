#include "device_registers.h"            /* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"

/*
실습 #1. LPIT0의 ch0,ch1를 이용한 1[s]주기 생성, 
1[s]마다 '1’ 증가되는 Up-Counter회로 구성

1. 목적 : 
  LPIT0의 ch0를 이용한 1[s]주기 생성 -> 변수 1씩 증가
  LPIT0의 ch1을 이용한 FND Dynamic 구동 

2. 제한사항 :
  1) Display는 7-seg로 제한.- FND_DATA =PTD1~7, FND_Select =PTD8~11
  2) FND_DataVariable = Variable ‘num’
  3) FND Display는 배열을 이용한 알고리즘 적용
  4) LPIT0 ch0, ch1채널을 이용한 Timer Interrupt 사용

*/
int idle_counter = 0;
int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */


void WDOG_disable (void)
{
  WDOG->CNT=0xD928C520;     /* Unlock watchdog       */
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value   */
  WDOG->CS = 0x00002100;    /* Disable watchdog       */
}

void PORT_init (void)
{
  /*
   * ===============PORTD SEGMENT=====================
   */
  PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */
  PTD->PDDR |= 1<<0;   /* Port D0: Data Direction= output (default) */
  PORTD->PCR[0] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
}

void NVIC_init_IRQs(void)
{
	/*LPIT ch0 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (48 % 32);
	S32_NVIC->ISER[1] |= 1 << (48 % 32);
	S32_NVIC->IP[48] = 0xA0;
}

void LPIT0_init(void)
{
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
}

void LPIT0_Ch0_IRQHandler (void)
{
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  /* Clear LPIT0 timer flag 0 */
	PTD->PTOR |= 1<<0;
	
	lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
	
}

int main(void)
{ 
   WDOG_disable();/* Disable Watchdog in case it is not done in startup code */
   PORT_init();            /* Configure ports */
   SOSC_init_8MHz();       /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */
   NVIC_init_IRQs();       /* Enable desired interrupts and priorities */
   LPIT0_init();
   
	 while(1)
		 idle_counter++;
	
	 return 0;
}

