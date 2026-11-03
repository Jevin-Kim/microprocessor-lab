/*
실습문제 5-4 (개인적인 추가 과제)
Keypad 입력한 숫자 순서대로 7-segment 출력
➢ 0~9 버튼 입력한 순서대로 7-segment에 최대 4자리 출
-> 4444가 눌려지면 스피커 울림 까지 추가
*/
#include "device_registers.h"
#include "clocks_and_modes.h"

uint32_t lpit0_ch0_flag_counter = 0;  /* LPIT0 timeout counter */

uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
uint32_t FND_SEL[4] = {0x0100, 0x0200, 0x0400, 0x0800};

uint32_t j = 0; /* FND select pin index */

uint32_t num0,num1,num2,num3;  /* num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000' */

uint32_t Dtime = 0; /* Delay Time Setting Variable */


void PORT_init(void)
{
   /*
   * ===============PORT-E KEYPAD===================
   */

   PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT E */

   PTE->PDDR |= 1<<12|1<<14|1<<15;  /* Port E12,E14-E15:  Data Direction = output */
   PTE->PDDR &= ~(1<<0);  /* Port E0: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<1);  /* Port E1: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<2);  /* Port E2: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<3);  /* Port E3: Data Direction= input (default) */

   PORTE->PCR[0] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E0: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[1] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E1: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[2] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E2: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[3] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E3: MUX = GPIO, input filter enabled, internal pull-down enabled */

   PORTE->PCR[12]  = PORT_PCR_MUX(1);  /* Port E12: MUX = GPIO  */
   PORTE->PCR[14]  = PORT_PCR_MUX(1);  /* Port E14: MUX = GPIO  */
   PORTE->PCR[15]  = PORT_PCR_MUX(1);  /* Port E15: MUX = GPIO  */

   /*
   * ===============PORT-D FND, 피에조 부저=====================
   */

   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */

   PTD->PDDR |= (1<<1);   /* Port D1: Data Direction = output */
   PTD->PDDR |= (1<<2);   /* Port D2: Data Direction = output */
   PTD->PDDR |= (1<<3);   /* Port D3: Data Direction = output */
   PTD->PDDR |= (1<<4);   /* Port D4: Data Direction = output */
   PTD->PDDR |= (1<<5);   /* Port D5: Data Direction = output */
   PTD->PDDR |= (1<<6);   /* Port D6: Data Direction = output */
   PTD->PDDR |= (1<<7);   /* Port D7: Data Direction = output */

   PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
   PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
   PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
   PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
   PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
   PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
   PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

   PTD->PDDR |= 1<<8|1<<9|1<<10|1<<11;  /* Data Direction = output */
	 
   PORTD->PCR[8] = PORT_PCR_MUX(1);  /* Port D8: MUX = GPIO */
   PORTD->PCR[9] = PORT_PCR_MUX(1);  /* Port D9: MUX = GPIO */
   PORTD->PCR[10] = PORT_PCR_MUX(1);  /* Port D10: MUX = GPIO */
   PORTD->PCR[11] = PORT_PCR_MUX(1);  /* Port D11: MUX = GPIO */
   
   //피에조 부저
   PTD->PDDR |= 1<<12; /* Data Direction = output */
   PORTD->PCR[12] = PORT_PCR_MUX(1);  /* Port D12: MUX = GPIO */
   PTD->PCOR |= 1<<12; /* 부저 off */

   
  
}

void WDOG_disable(void)
{
   WDOG->CNT = 0xD928C520;  /* Unlock watchdog */
   WDOG->TOVAL = 0x0000FFFF;  /* Maximum timeout value */
   WDOG->CS = 0x00002100;  /* Disable watchdog */
}

void LPIT0_init(uint32_t delay)
{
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

void delay_us(uint32_t us)
{
   LPIT0_init(us);  /* Initialize PIT0 for 1 second timeout  */
   while((LPIT0->MSR & 0x01 /*LPIT_MSR_TIF0_MASK*/) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= 0x00;  // LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}


void Seg_out(uint32_t number)
{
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

   
uint32_t KeyScan(void)
{ 
   uint32_t Kbuff = 555;//uint32_t KeyScan(void) 함수에 사용되는 전역변수
    
   Dtime = 1000;
 
   PTE->PSOR |= 1<<12;
   delay_us(Dtime);
   if(PTE->PDIR &(1<<0)) Kbuff=1;  //1
   if(PTE->PDIR &(1<<1)) Kbuff=4;  //4
   if(PTE->PDIR &(1<<2)) Kbuff=7;  //7
   if(PTE->PDIR &(1<<3)) Kbuff=11;  //*
   PTE->PCOR |= 1<<12;

   PTE->PSOR |= 1<<14;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=2;  //2
   if(PTE->PDIR & (1<<1)) Kbuff=5;  //5
   if(PTE->PDIR & (1<<2)) Kbuff=8;  //8
   if(PTE->PDIR & (1<<3)) Kbuff=0;  //0
   PTE->PCOR |= 1<<14;

   PTE->PSOR |= 1<<15;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=3;  //3
   if(PTE->PDIR & (1<<1)) Kbuff=6;  //6
   if(PTE->PDIR & (1<<2)) Kbuff=9;  //9
   if(PTE->PDIR & (1<<3)) Kbuff=12;  //#
   PTE->PCOR |= 1<<15;

   return Kbuff;
}
int do_malrodi(void)
{   //도어락이 열렸어 1이 출력되면 멜로디 출력이 끝난거임
    PTD->PSOR |= 1<<12;  /* Buzzor on */ 
    delay_us(1000); //1ms
    PTD->PCOR |= 1<<12;  /* Buzzor off */ 
    delay_us(1000000); //0.1s
    PTD->PSOR |= 1<<12;  /* Buzzor on */ 
    delay_us(1000); //1ms
    PTD->PCOR |= 1<<12;  /* Buzzor off */ 
    delay_us(1000000); //0.1s
    
    return 1;
}
int main(void)
{
   WDOG_disable();  /* Disable Watchdog in case it is not done in startup code */
   PORT_init();  /* Configure ports */
   SOSC_init_8MHz();  /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();  /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   int key = 0; //지금 눌려진 키페드
   int past_key = 0;
   int desplay_num = 0; //디스플레이 오타남
    while(1)
     {  
       key = KeyScan();
       if ((key < 10) && (key != past_key))       { // KeyScan()이 바뀌었어.
         desplay_num = (desplay_num*10 +  key)%10000;
       }
       past_key = key;
       Seg_out(desplay_num);
       if (desplay_num == 4444) {
         if (do_malrodi() == 1) {
           }
     }
  }
 }