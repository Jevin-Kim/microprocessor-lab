/* 추가실습 : 이전 신습문제 6-2)7-segment GPIO 연결 후 가변저항의 ADC 값에 따라 숫자 값 표시 에서 인터럽트를 사용하라.
스위치 1 : 카운팅, 스위치 2: 모드 변경
모드 0: cda 값을 세그먼트에 출력 / 모드 1 : 카운팅 값을 세그먼트에 출력
모드 표시용 LED 필요
*/

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

//스위치 핀 번호 디파인
  # define SW1 11 //모드 변경
  # define SW2 8 //카운팅


//전역변수
  uint32_t lpit0_ch0_flag_counter = 0;  /* LPIT0 timeout counter */

  uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
  uint32_t FND_SEL[4] = {0x0100, 0x0200, 0x0400, 0x0800};

  uint32_t j = 0; /* FND select pin index */

  uint32_t num0,num1,num2,num3;  /* num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000' */

  uint32_t Dtime = 0; /* Delay Time Setting Variable */

  int mode = 0;
  unsigned int External_PIN=0; /* External_PIN:SW External input Assignment */
  int num; 
    
void PORT_init (void){ // 핀 정의

	/*핀 정의*/
  //포트 c : 버튼
  PCC->PCCn[PCC_PORTC_INDEX]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTC */
	PTC->PDDR &= ~(1<<SW1);		/* Port C11 Port Input set, value '0'*/
  PTC->PDDR &= ~(1<<SW2);		/* Port C8 Port Input set, value '0'*/
  
  // PORTC_n pin GPIO and Falling-edge Set
  PORTC->PCR[SW1] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
  PORTC->PCR[SW1] |=(10<<16);  // 11번 스위치가 눌리면 하강엣지에서 인터럽트를 발생시켜라 (하강 에지 감지 모드)
 
  PORTC->PCR[SW2] |= PORT_PCR_MUX(1); // Port C11 mux = GPIO
  PORTC->PCR[SW2] |=(10<<16);  // Port C12 IRQC : interrupt on Falling-edge 
 
  
  
  // 포트 D - 세그먼트
   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */
  
  for (int i=1; i <= 7; i++){ //D1~7 : 세그먼트 숫자
    PORTD->PCR[i] = PORT_PCR_MUX(1);  /* Port D1: MUX = GPIO */
    PTD->PDDR |= (1<<i);              /* Port D1: Data Direction = output */
   }
  for (int i=8; i <=11; i++) { //D8~11 : 세그먼트 자릿수
    PORTD->PCR[i] = PORT_PCR_MUX(1);  /* Port D8: MUX = GPIO */
    PTD->PDDR |= 1<<i;                /* Data Direction = output */
   }
  PORTD->PCR[0] = PORT_PCR_MUX(1);  /* Port D1: MUX = GPIO */
  PTD->PDDR |= (1<<1);              /* Port D1: Data Direction = output */
   
 }


void WDOG_disable (void){
  WDOG->CNT=0xD928C520;     /* Unlock watchdog 		*/
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;    /* Disable watchdog 		*/
}

void LPIT0_init(uint32_t delay){
   uint32_t timeout;
   /*
    * LPIT Clocking:
    */
   PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
   PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

   /*
    * LPIT Initialization:
    */
   LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

   timeout = delay*40;  /* ms setting*40000 us setting *40 */
   LPIT0->TMR[0].TVAL = timeout;  /* Chan 0 Timeout period: 40M clocks */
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

void delay_us(uint32_t us){
   LPIT0_init(us);                                         /* Initialize PIT0 for 1 second timeout  */
   while((LPIT0->MSR & 0x01/*LPIT_MSR_TIF0_MASK*/) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR = 0x01;        // LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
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

  // External input Check Behavior Assignment
  // 여기서 눌려진 스위치의 종류에 따라 다른 작업을 한다.
	switch (External_PIN){
		case 1: //더하기 1
      if((num < 9999)&&(num >= 0)){num += 1;} //언더오버플로우 방지
			External_PIN=0;
			break;
    case 2: //모드 토글
      if(mode == 0){mode = 1;PTD->PSOR |= 1<<0; } //언더오버플로우 방지
      else {mode = 0;PTD->PSOR |= 1<<0;}
      External_PIN=0;
      break;    
		default:
			break;
	}
  
      // 작업 이후에는 반드시 인터럽트 플러그를 꺼야한다. Port Control Register ISF bit '1' set
      PORTC->PCR[SW1] |= 0x01000000; 
      PORTC->PCR[SW2] |= 0x01000000;
}

void Seg_out(uint32_t number){
   Dtime = 1000;

   num3 = (number/1000)%10;
   num2 = (number/100)%10;
   num1 = (number/10)%10;
   num0 = number%10;

   // 1000
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num3];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 100
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num2];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 10
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num1];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 1
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num0];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j=0;
}

void cda(adcResultInMv) { //cda 출력 함수
  convertAdcChan(13);                   /* Convert Channel AD13 */
  while(adc_complete()==0){}            /* Wait for conversion complete flag 	*/
  adcResultInMv = read_adc_chx();       /* Get channel's conversion results in mv */
   
  int votage_level = 5000/10; //adc의 레퍼런스 전압 5000mv를 10구간으로 나누어
  int display_num = adcResultInMv/votage_level; //출력해야 하는 수
  Seg_out(display_num);
}

int countting (int num){ // 모두 1용
  Dtime = 1000;
  	num3=(num/1000)%10;
		num2=(num/100)%10;
		num1=(num/10)%10;
		num0= num%10;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num3];
	    delay_us(Dtime);
		PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num2];
	    delay_us(Dtime);
   	    PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num1];
	    delay_us(Dtime);
	    PTD->PCOR = 0xfff;
		j++;

		PTD->PSOR = FND_SEL[j];
		PTD->PCOR =0xff;
		PTD->PSOR = FND_DATA[num0];
	    delay_us(Dtime);
  	    PTD->PCOR = 0xfff;
		j=0;
  }
int main(void){
  
  //초기화
  volatile uint32_t adcResultInMv=0;	/*< ADC0 Result in miliVolts */
  WDOG_disable();        /* Disable WDOG												*/
  SOSC_init_8MHz();      /* Initialize system oscillator for 8 MHz xtal 				*/
  SPLL_init_160MHz();    /* Initialize SPLL to 160 MHz with 8 MHz SOSC 				*/
  NormalRUNmode_80MHz(); /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash*/
  PORT_init();		        /* Init  port clocks and gpio outputs 						*/
  ADC_init();            /* Init ADC resolution 12 bit									*/
  NVIC_init_IRQs();
 
	  for(;;){   //메인 루프
      if (mode == 0){ cda(adcResultInMv);}
      else {countting (num);}
  }
}
