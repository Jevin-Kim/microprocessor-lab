/*실험 2-1 : 빨강 LED 켜기
- 디파인 부분은 헤더파일로 처리
- PTD0을 PTD15로 일괄 변경 하면 됨
- PCR0도 PCR15로 일괄 변경
*/

#include "led_test.h"

int main(void)
{
	PCC_PORTC |= (1<<CGC_BIT); // PORTC clock enable
	PORTC_PCR12 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for SW2
	PORTC_PCR12 |= (1<<MUX_BITS); 
	GPIOC_PDDR &= ~(1<< PTC12); // set to input for SW2

	PCC_PORTD |= (1<<CGC_BIT); // PORTD clock enable
	PORTD_PCR15 &= ~((0b111)<<MUX_BITS); // set 10-8 MUXBIT to 001 for 빨강 LED
	PORTD_PCR15 |= (1<<MUX_BITS);
	GPIOD_PDDR |= (1<<PTD15); // set to output for Blue LED
	
	for(;;) // while(1)
	{
		if(GPIOC_PDIR & (1<<PTC12))
			GPIOD_PCOR |= (1<<PTD15);	// Blue LED ON when push SW2
		else
			GPIOD_PSOR |= (1<<PTD15); 
	}
}
	