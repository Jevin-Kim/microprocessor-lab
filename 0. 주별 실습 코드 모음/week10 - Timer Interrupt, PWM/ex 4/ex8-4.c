/*
실습 #4. 
1[s]마다 '1’ 증가되는 Up-Counter회로 구성 -> 시계로 발전
1. 목적 : 
  LPIT0의 ch0를 이용한 0.5[s]주기 생성 -> 변수 0.5씩 증가
  0.5초마다 : 세그먼트 토글
  LPIT0의 ch1을 이용한 FND Dynamic 구동 
2. 제한사항 :
  1) Display는 7-seg로 제한.- FND_DATA =PTD1~7, FND_Select =PTD8~13, FND_클럭 =PTD_15
  2) FND_DataVariable = Variable ‘num’
  3) FND Display는 배열을 이용한 알고리즘 적용
  4) LPIT0 ch0, ch1채널을 이용한 Timer Interrupt 사용

*/


#include "device_registers.h"            /* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"

int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */
int lpit0_ch1_flag_counter = 0; /*< LPIT0 timeout counter */
unsigned int num,num0,num1,num2,num3,num4,num5 = 0;
unsigned int FND_DATA[10]={0x7E, 0x0C,0xB6,0x9E,0xCC,0xDA,0xFA,0x4E,0xFE,0xCE}; // 0~9 number
unsigned int FND_SEL[6]={0x0040,0x0080,0x0100,0x0200,0x0400,0x0800};
unsigned int j = 0; /*FND select pin index */


void WDOG_disable (void)
{
  WDOG->CNT=0xD928C520;     /* Unlock watchdog       */
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value    */
  WDOG->CS = 0x00002100;    /* Disable watchdog       */
}

void PORT_init (void)
{
  /*
   * ===============PORTE SEGMENT=====================
   */
  PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT E */
  PTD->PDDR |= 1<<1|1<<2|1<<3|1<<4|1<<5|1<<6|1<<7;   /* Port E0: Data Direction= output (default) */
  PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
  PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
  PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
  PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
  PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
  PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
  PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

  PTD->PDDR |= 1<<8|1<<9|1<<10|1<<11|1<<12|1<<13; 
  PORTD->PCR[8] = PORT_PCR_MUX(1); /* Port D8: MUX = GPIO */
  PORTD->PCR[9] = PORT_PCR_MUX(1); /* Port D9: MUX = GPIO */
  PORTD->PCR[10] = PORT_PCR_MUX(1); /* Port D10: MUX = GPIO */
  PORTD->PCR[11] = PORT_PCR_MUX(1); /* Port D11: MUX = GPIO */
  PORTD->PCR[12] = PORT_PCR_MUX(1); /* Port D12: MUX = GPIO */
  PORTD->PCR[13] = PORT_PCR_MUX(1); /* Port D13: MUX = GPIO */
  
  PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D14: MUX = GPIO */

}

void NVIC_init_IRQs(void)
{
	/*LPIT ch0 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (48 % 32);
	S32_NVIC->ISER[1] |= 1 << (48 % 32);
	S32_NVIC->IP[48] = 0x00;
	/*LPIT ch1 overflow set*/
	S32_NVIC->ICPR[1] |= 1 << (49 % 32);
	S32_NVIC->ISER[1] |= 1 << (49 % 32);
	S32_NVIC->IP[49] = 0x0B;
}

void LPIT0_init()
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


void LPIT0_Ch1_IRQHandler (void)
{	  /* delay counter */
	unsigned int k;
	
	k = j++ & 7;
	
	PTD->PCOR = 0xffff;
	
  num5=(num/100000)%10;
  num4=(num/10000)%10;
	num3=(num/1000)%10;
	num2=(num/100)%10;
	num1=(num/10)%10;
	num0= num%10;
	
  switch(k)
  {
		case 0:
		// 100000
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num5];
			break;
		
		case 1:
		// 10000
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num4];
			break;
  
		case 2:
		// 1000
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num3];
			break;
	
		case 3:
		// 100
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num2];
			break;
    case 4:
		// 10
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num1];
			break;
    case 5:
		// 1
			PTD->PSOR = FND_SEL[k];
			PTD->PSOR = FND_DATA[num0];
			break;
  }
	
	lpit0_ch1_flag_counter++;         /* Increment LPIT1 timeout counter */
	LPIT0->MSR |= LPIT_MSR_TIF1_MASK;  /* Clear LPIT0 timer flag 1 */
}

void LPIT0_Ch0_IRQHandler (void)
{
  lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  /* Clear LPIT0 timer flag 0 */
	num++; // 이 코드 위에 저 플러그 코드 두개를 선행해야 오류가 안남. 저 코드 두 개를 밑에 넣으면 2씩 올라감 (이유는 모르겠음 뭔가 하드웨어적인 오류인 듯)
  
	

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

   while(1);
}
