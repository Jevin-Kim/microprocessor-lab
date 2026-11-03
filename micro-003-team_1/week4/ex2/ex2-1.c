/*실험 2-1 : 원본 
*/

#define PCC_BASE 0x40065000 //PORT CLOCK BASE address
#define PCC_PORTC *((volatile unsigned*) (PCC_BASE + 0x12c))
#define PCC_PORTD *((volatile unsigned*) (PCC_BASE + 0x130))
	
#define CGC_BIT 30 // CGC 30th bit

#define PORTC_BASE 0x4004b000 // PORTC base address
#define PORTC_PCR12 *((volatile unsigned*) (PORTC_BASE + 0x30)) // SW2
#define PORTC_PCR13 *((volatile unsigned*) (PORTC_BASE + 0x34)) // SW3
	

#define PORTD_BASE 0x4004c000 // PORTD base address
#define PORTD_PCR0 *((volatile unsigned*) (PORTD_BASE + 0x0)) // Blue LED
#define PORTD_PCR15 *((volatile unsigned*) (PORTD_BASE + 0x3c)) // Red LED
#define PORTD_PCR16 *((volatile unsigned*) (PORTD_BASE + 0x40)) // Green LED
	


#define MUX_BITS 8

#define GPIOC_BASE 0x400ff080 // GPIO BASE address for SW
#define GPIOC_PDIR *((volatile unsigned*)(GPIOC_BASE + 0x10)) //SW input
#define GPIOC_PDDR *((volatile unsigned*)(GPIOC_BASE + 0x14)) //SW direction
	
#define GPIOD_BASE 0x400ff0c0 // GPIO BASE address for LED
#define GPIOD_PSOR *((volatile unsigned*)(GPIOD_BASE + 0x04)) //LED SET
#define GPIOD_PCOR *((volatile unsigned*)(GPIOD_BASE + 0x08)) //LED CLEAR
#define GPIOD_PTOR *((volatile unsigned*)(GPIOD_BASE + 0x0c)) //LED TOGGLE
#define GPIOD_PDDR *((volatile unsigned*)(GPIOD_BASE + 0x14)) //LED direction
	
#define PTD0 0 // Blue LED
#define PTD15 15 // Red LED
#define PTC12 12 // SW2
#define PTC13 13 // SW3 

int main(void)
{
	PCC_PORTC |= (1<<CGC_BIT); // PORTC clock enable
	PORTC_PCR12 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for SW2
	PORTC_PCR12 |= (1<<MUX_BITS); 
	GPIOC_PDDR &= ~(1<< PTC12); // set to input for SW2

	PCC_PORTD |= (1<<CGC_BIT); // PORTD clock enable
	PORTD_PCR0 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for Blue LED
	PORTD_PCR0 |= (1<<MUX_BITS);
	GPIOD_PDDR |= (1<<PTD0); // set to output for Blue LED
	
	for(;;) // while(1)
	{
		if(GPIOC_PDIR & (1<<PTC12))
			GPIOD_PCOR |= (1<<PTD0);	// Blue LED ON when push SW2
		else
			GPIOD_PSOR |= (1<<PTD0); 
	}
}
	