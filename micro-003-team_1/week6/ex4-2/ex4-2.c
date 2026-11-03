/* 
 실습문제 2
4자리 숫자 표시 : 1234

- 동작 확인 완 : <26.10.06 16:34>
*/

#include "device_registers.h" //표준 헤더파일.
#include "clocks_and_modes.h" //클럭 활성화 헤더파일 
/* "clocks_and_modes.h" 종속
- void LPIT0_init (uint32_t delay)
- void delay_ms (volatile int ms)/
*/

int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */

void LPIT0_init (uint32_t delay){ //delay_ms() 함수 사용을 위한 레지스터 초기화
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
  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout=delay* 40000;
  LPIT0->TMR[0].TVAL = timeout;      /* Chan 0 Timeout period: 40M clocks */
  LPIT0->TMR[0].TCTRL |=  0x11;//.................LPIT_TMR_TCTRL_T_EN_MASK;
                                     /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */

                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_ms (volatile int ms){ // ms 만큼 작동을 딜레이
   LPIT0_init(ms);           /* Initialize PIT0 for 1 second timeout  */
   while (0 == (LPIT0->MSR &  0x01/*LPIT_MSR_TIF0_MASK*/)) {} /* Wait for LPIT0 CH0 Flag */
               lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
               LPIT0->MSR |= 0x00;//............LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void PORT_init (void) {//입출력 포트 선언
     /*
      * ===============PORTE SEGMENT=====================
      */
     /* Enable clock for PORT D */
        PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
     /* Port D1-D7: 세그먼트의 "선" | 데이터 방향= output (default) */ 
        PTD->PDDR |= 1<<1| 1<<2| 1<<3| 1<<4| 1<<5| 1<<6| 1<<7;  //for 문을 안쓰고, 이렇게 한 줄로 여러개의 포트를 활성화 할 수 있구나...
         PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
         PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
         PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
         PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
         PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
         PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
         PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

     /* Port D10-D11: n번째 세그먼트의 전원 | 데이터 방향 = output (default) */
     /* 번호읽기 편하게 하기 위해서 강의자료에 기입된 것과 포트 순서를 바꾸었다. 이 곳부터는 각주를 참조해라. */
         PTD->PDDR |=1<<10|1<<11|1<<12|1<<13; 
           PORTD->PCR[10] = PORT_PCR_MUX(1); /* com6 천의 자릿수     Port D10: MUX = GPIO */
           PORTD->PCR[11] = PORT_PCR_MUX(1); /* com5 백의 자릿수    Port D11: MUX = GPIO */
           PORTD->PCR[12] = PORT_PCR_MUX(1); /* com4 십의 자릿수   Port D12: MUX = GPIO */
           PORTD->PCR[13] = PORT_PCR_MUX(1); /* com3 일의 자릿수  Port D13: MUX = GPIO */



  
}

void num (int nom){ //매개변수(1자리수)를 1개의 세그먼트에 출력한다.
	/*
	 	   A
		 ѤѤѤѤ 
	        	      
	 F   	      B
	            G    
	       ѤѤѤѤѤ 
	        	      
	  E  	      C
	        	      
	       ѤѤѤѤѤ        DOT
		   D
	*/
   switch(nom){
   case 0:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PSOR |= 1<<5;//PTD5; // FND E ON
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PCOR |= 1<<7;//PTD7; // 
         break;
      case 1:
         PTD-> PCOR |= 1<<1;//PTD1; //
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PCOR |= 1<<4;//PTD4; //
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PCOR |= 1<<6;//PTD6; //
         PTD-> PCOR |= 1<<7;//PTD7; //
         break;
      case 2:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PCOR |= 1<<3;//PTD3; //
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PSOR |= 1<<5;//PTD5; // FND E ON
         PTD-> PCOR |= 1<<6;//PTD6; //
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 3:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PCOR |= 1<<6;//PTD6; //
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 4:
         PTD-> PCOR |= 1<<1;//PTD1; //
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PCOR |= 1<<4;//PTD4; //
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 5:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PCOR |= 1<<2;//PTD2; // 
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 6:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PCOR |= 1<<2;//PTD2; // 
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PSOR |= 1<<5;//PTD5; // FND E ON
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 7:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PCOR |= 1<<4;//PTD4; //
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PCOR |= 1<<7;//PTD7; //
         break;
      case 8:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PSOR |= 1<<5;//PTD5; // FND E ON
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;
      case 9:
         PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
         PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
         PTD-> PSOR |= 1<<3;//PTD3; // FND C ON
         PTD-> PSOR |= 1<<4;//PTD4; // FND D ON
         PTD-> PCOR |= 1<<5;//PTD5; //
         PTD-> PSOR |= 1<<6;//PTD6; // FND F ON
         PTD-> PSOR |= 1<<7;//PTD7; // FND G ON
         break;

   }

}

void Seg_out_qudra(int number){ //매개변수(4자리수)를 2개의 세그먼트에 출력한다. 교수님 제공 함수의 개량판 (2ms로 반짝반짝) [종속함수] num (int nom)
   int j;
   int d1000, d100, d10, d1;
    d1000 = number /1000;        //천의 자릿수
    d100  = number % 1000/100;    //백의 자릿수
    d10   = number % 100/10;      //십의 자릿수
    d1    = number % 10;          //일의 자릿수
   for( j = 0 ; j < 10 ; j++){
     //com6 천의 자릿수     Port D10: MUX = GPIO
     //1000
     num(d1000);
     PTD-> PSOR |= 1<<10;
     PTD-> PCOR |= 1<<11;
     PTD-> PCOR |= 1<<12;
     PTD-> PCOR |= 1<<13; 
     delay_ms(2);

     //100
     num(d100);
     PTD-> PCOR |= 1<<10;
     PTD-> PSOR |= 1<<11;
     PTD-> PCOR |= 1<<12;
     PTD-> PCOR |= 1<<13;
     delay_ms(2);

     //10
     num(d10);
     PTD-> PCOR |= 1<<10;
     PTD-> PCOR |= 1<<11;
     PTD-> PSOR |= 1<<12;
     PTD-> PCOR |= 1<<13;
     delay_ms(2);
     
     //1
     num(d1);
     PTD-> PCOR |= 1<<10;
     PTD-> PCOR |= 1<<11;
     PTD-> PCOR |= 1<<12;
     PTD-> PSOR |= 1<<13;
     delay_ms(2);
    }
}

int main(void){ //메인 루프
   PORT_init();            /* Configure ports */
   SOSC_init_8MHz();       /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   while(1){
     Seg_out_qudra(1234);
    }
}

