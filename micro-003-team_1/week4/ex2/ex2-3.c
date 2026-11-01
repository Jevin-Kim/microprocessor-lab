/*실험 2-2 : SW2 누르면 RED LED ON, 때면, BLUE LED ON
- 디파인 부분은 헤더파일로 처리
- PTD0 : 블루
- PCR15 : 레드
*/

#include "led_test.h"

int main(void)
{
	PCC_PORTC |= (1<<CGC_BIT); // PORTC clock enable
	PORTC_PCR12 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for SW2
	PORTC_PCR12 |= (1<<MUX_BITS); 
	GPIOC_PDDR &= ~(1<< PTC12); // set to input for SW2

	PCC_PORTD |= (1<<CGC_BIT); // PORTD clock enable
//파랑 LED
	PORTD_PCR0 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for 파랑 LED
	PORTD_PCR0 |= (1<<MUX_BITS);
	GPIOD_PDDR |= (1<<PTD0); // set to output for 파랑 LED
//빨강 LED
	PORTD_PCR15 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for 빨강 LED
	PORTD_PCR15 |= (1<<MUX_BITS);
	GPIOD_PDDR |= (1<<PTD15); // set to output for 빨강 LED
	
	
	for(;;) // while(1)
	{
		if(GPIOC_PDIR & (1<<PTC12)){
			GPIOD_PCOR |= (1<<PTD15);	// 빨강 LED ON when push SW2
			GPIOD_PSOR |= (1<<PTD0); 	// 파랑 LED OFF when push SW2
		}
		else{
			GPIOD_PCOR |= (1<<PTD0);		// 파랑 LED ON when push SW2
			GPIOD_PSOR |= (1<<PTD15); 	// 빨강 LED OFF when push SW2
		}
	}
}
	