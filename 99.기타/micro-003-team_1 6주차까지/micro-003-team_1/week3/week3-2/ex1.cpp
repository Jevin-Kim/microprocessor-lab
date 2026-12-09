
#include "device_registers.h"
a
#define PTD0 0
#define PTC12 12

int main()
{
	//WDOG_disable();
	PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;
	PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
	
	PORTD->PCR[0] = PORT_PCR_MUX(1);
	PORTC->PCR[12] = PORT_PCR_MUX(1);
	
	PTD->PDDR |= 1<<PTD0;
	PTC->PDDR &= ~((unsigned int)1<<PTC12);
	
	while(1)
	{
		if(PTC->PDIR &(1<<PTC12))	
			PTD->PCOR |= 1<<PTD0;
		else 
			PTD->PSOR |= 1<<PTD0;
	}
}