/*
 * main.c       UART transmission simple example
 * 2016 Mar 17 O Romero - Initial version
 * 2016 Oct 31 SM: Clocks adjusted for 160 MHz SPLL
 *
 */

//#include "S32K144.h" /* include peripheral declarations S32K144 */
#include "device_registers.h"           // Device header
#include "clocks_and_modes.h"
#include "LPUART.h"

char data=0;
void PORT_init (void) {
  PCC->PCCn[PCC_PORTC_INDEX ]|=PCC_PCCn_CGC_MASK; /* Enable clock for PORTC */
  PORTC->PCR[6]|=PORT_PCR_MUX(2);           /* Port C6: MUX = ALT2,UART1 TX */
  PORTC->PCR[7]|=PORT_PCR_MUX(2);           /* Port C7: MUX = ALT2,UART1 RX */
	
	PCC->PCCn[PCC_PORTD_INDEX ]|=PCC_PCCn_CGC_MASK; /* Enable clock for PORTD */
	PTD->PDDR |= 1<<15|1<<16|1<<0;	/* Data Direction = output */
  PORTD->PCR[15]|=PORT_PCR_MUX(1);           /* Port D15: MUX = GPIO */
  PORTD->PCR[16]|=PORT_PCR_MUX(1);           /* Port D16: MUX = GPIO */
	PORTD->PCR[0]|=PORT_PCR_MUX(1);           /* Port D0: MUX = GPIO */
}

void WDOG_disable (void){
  WDOG->CNT=0xD928C520;     /* Unlock watchdog */
  WDOG->TOVAL=0x0000FFFF;   /* Maximum timeout value */
  WDOG->CS = 0x00002100;    /* Disable watchdog */
}

int main(void)
{
  WDOG_disable();        /* Disable WDGO*/
  SOSC_init_8MHz();      /* Initialize system oscilator for 8 MHz xtal */
  SPLL_init_160MHz();    /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
  NormalRUNmode_80MHz(); /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */
  SystemCoreClockUpdate();
	
	PORT_init();           /* Configure ports */
  LPUART1_init();        /* Initialize LPUART @ 9600*/
  LPUART1_transmit_string("- Running LPUART example 2...\n\r");     /* Transmit char string */
  LPUART1_transmit_string("- Input character r, g or b to turn on BUILT-IN RED, GREEN, BLUE LED,\n\r  respectively and input x, y or z to turn on two of them...\n\r"); /* Transmit char string */
	
	PTD->PSOR |= 1<<15|1<<16|1<<0; /* turn off all LEDs */

  for(;;) {
	  LPUART1_transmit_char('>');  		/* Transmit prompt character */
	  data = LPUART1_receive_char();
		LPUART1_transmit_char(data);
		LPUART1_transmit_char('\n');
		LPUART1_transmit_char('\r');
		
		switch(data)
		{
			case 'r':
				PTD->PCOR |= 1<<15;
				PTD->PSOR |= 1<<16|1<<0;
				break;
			
			case 'g':
				PTD->PCOR |= 1<<16;
				PTD->PSOR |= 1<<15|1<<0;
				break;
			
			case 'b':
				PTD->PCOR |= 1<<0;
				PTD->PSOR |= 1<<15|1<<16;
				break;
			
			case 'x':										/* R, G LEDs turn on, B LED turn off */
				PTD->PCOR |= 1<<15;
				PTD->PCOR |= 1<<16;
				PTD->PSOR |= 1<<0;
				break;
			
			case 'y':										/* G, B LEDs turn on, R LED turn off */
				PTD->PCOR |= 1<<16;
				PTD->PCOR |= 1<<0;
				PTD->PSOR |= 1<<15;
				break;
			
			case 'z':										/* R, B LEDs turn on, G LED turn off */
				PTD->PCOR |= 1<<15;
				PTD->PCOR |= 1<<0;
				PTD->PSOR |= 1<<16;
				break;
			
			default:
				PTD->PSOR |= 1<<15|1<<16|1<<0;
		}
  }
}


