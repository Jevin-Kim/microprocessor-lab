//
#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

void PORT_init (void)
{
	/*!
	 * Pins definitions
	 * ===================================================
	 *
  * Pin number | D1~D8 : 8개의 led

	 */
  PCC->PCCn[PCC_PORTD_INDEX ]|=PCC_PCCn_CGC_MASK;   /* Enable clock for PORTD */
  for (int i=1; i<9;i++){
    PORTD->PCR[i]  = PORT_PCR_MUX(1);   /* Port D1~8: MUX = GPIO  */
  }
  for (int j=1; j<9;j++){
    PTD->PDDR |= 1<<j;		              /* Port D1~8:  Data Direction = output */
  }
}

void WDOG_disable (void)
{
  WDOG->CNT=0xD928C520;     /* Unlock watchdog 		*/
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;    /* Disable watchdog 		*/
}

int main(void)
{
  uint32_t adcResultInMv=0;	/*< ADC0 Result in miliVolts */
//초기화
  WDOG_disable();        /* Disable WDOG												*/
  SOSC_init_8MHz();      /* Initialize system oscillator for 8 MHz xtal 				*/
  SPLL_init_160MHz();    /* Initialize SPLL to 160 MHz with 8 MHz SOSC 				*/
  NormalRUNmode_80MHz(); /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash*/
  PORT_init();		     /* Init  port clocks and gpio outputs 						*/
  ADC_init();            /* Init ADC resolution 12 bit									*/
  
  int votage_level = 5000/8; //adc의 레퍼런스 전압 5v를 8구간으로 나누어
  
  
//메인 로직 시작
  
	  for(;;)
	  {
		convertAdcChan(13);                   /* Convert Channel AD13 */
		while(adc_complete()==0){}            /* Wait for conversion complete flag 	*/
		adcResultInMv = read_adc_chx();       /* Get channel's conversion results in mv */
 
      for (int n=1; n<9; n++){ //일단 다 꺼
        PTD->PSOR |= 1<<n;
      }
      PTD->PCOR |= 1<<((adcResultInMv/votage_level)+1); //특정 led만 켜 지금 읽히는 전앖/(5000/8)+1 = 켜는 핀;
  }
}
