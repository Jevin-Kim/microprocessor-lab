#include "device_registers.h"
#include "clocks_and_modes.h"

int lpit0_ch0_flag_counter = 0;	/* LPIT0 타임아웃 카운터 */

void PORT_init (void)
{
	/* PORTD 클록 활성화 및 FND 출력 핀 설정 */
	PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;	/* PORTD의 클록 활성화 */
	PTD->PDDR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;	/* 포트 D1~7: 데이터 방향 = 출력 */
	PTD->PDDR |= 1<<8 | 1<<9 | 1<<10 | 1<<11;	/* 포트 D8~11: FND 선택 핀 = 출력 */
	
	PORTD->PCR[1] = PORT_PCR_MUX(1);	/* 포트 D1(A): MUX = GPIO */
	PORTD->PCR[2] = PORT_PCR_MUX(1);	/* 포트 D2(B): MUX = GPIO */
	PORTD->PCR[3] = PORT_PCR_MUX(1);	/* 포트 D3(C): MUX = GPIO */
	PORTD->PCR[4] = PORT_PCR_MUX(1);	/* 포트 D4(D): MUX = GPIO */
	PORTD->PCR[5] = PORT_PCR_MUX(1);	/* 포트 D5(E): MUX = GPIO */
	PORTD->PCR[6] = PORT_PCR_MUX(1);	/* 포트 D6(F): MUX = GPIO */
	PORTD->PCR[7] = PORT_PCR_MUX(1);	/* 포트 D7(G): MUX = GPIO */
	PORTD->PCR[8] = PORT_PCR_MUX(1);	/* 포트 D8(COM1): MUX = GPIO */
	PORTD->PCR[9] = PORT_PCR_MUX(1);	/* 포트 D9(COM2): MUX = GPIO */
	PORTD->PCR[10] = PORT_PCR_MUX(1);	/* 포트 D10(COM3): MUX = GPIO */
	PORTD->PCR[11] = PORT_PCR_MUX(1);	/* 포트 D11(COM4): MUX = GPIO */
	
	/* PORTC 클록 활성화 및 Push Button 입력 핀 설정 */
	PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;	/* PORTC의 클록 활성화 */
	PTC->PDDR &= ~(1<<12);	/* 포트 C12: 데이터 방향 = 입력 */
	PORTC->PCR[12] = PORT_PCR_MUX(1);	/* 포트 C12: MUX = GPIO */
}

void WDOG_disable (void)
{
	WDOG->CNT = 0xD928C520;	/* 워치독 잠금 해제 */
	WDOG->TOVAL = 0x0000FFFF;	/* 최대 타임아웃 값 */
	WDOG->CS = 0x00002100;	/* 워치독 비활성화 */
}

void LPIT0_init (uint32_t delay)
{
	uint32_t timeout;
	/*!
	 * LPIT 클로킹:
	 * ==============================
	 */
	PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);	/* 클록 소스 = 6 (SPLL2_DIV2_CLK) */
	PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;	/* LPIT0 레지스터에 클록 활성화 */

	/*!
	 * LPIT 초기화:
	 */
	LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;	/* DBG_EN=0: 디버그 모드에서 타이머 채널 정지 */
										/* DOZE_EN=0: DOZE 모드에서 타이머 채널 정지 */
										/* SW_RST=0: SW 리셋이 타이머 채널, 레지스터를 리셋하지 않음 */
										/* M_CEN=1: 모듈 클록 활성화 (다른 LPIT0 레지스터 작성 허용) */

	timeout = delay*40000;

	LPIT0->TMR[0].TVAL = timeout;	/* 채널 0 타임아웃 기간: 40M 클록 */
	LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
										/* T_EN=1: 타이머 채널 활성화 */
										/* CHAIN=0: 채널 체이닝 비활성화 */
										/* MODE=0: 32비트 주기적 카운터 모드 */
										/* TSOT=0: 타이머 재시작 기반 즉시 감소 */
										/* TSOI=0: 타이머가 타임아웃 후 정지하지 않음 */
										/* TROT=0: 타이머가 트리거 시 재로드되지 않음 */
										/* TRG_SRC=0: 외부 트리거 소스 */
										/* TRG_SEL=0: 타이머 채널 0 트리거 소스 선택 */
}

void delay_ms (volatile int ms)
{
	LPIT0_init(ms);	/* 1ms 타임아웃을 위해 LPIT0 초기화 */
	while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) /* LPIT0 CH0 플래그 대기 */
		lpit0_ch0_flag_counter++;	/* LPIT0 타임아웃 카운터 증가 */
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;	/* LPIT0 타이머 플래그 0 제거 */
}

void num (int nom)
{
	switch(nom) {
		case 0:	/* 0: A B C D E F */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PSOR |= 1<<5;	/* PTD5(E): ON */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PCOR |= 1<<7;	/* PTD7(G): OFF */
			break;
		case 1:	/* 1: B C */
			PTD->PCOR |= 1<<1;	/* PTD1(A): OFF */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PCOR |= 1<<4;	/* PTD4(D): OFF */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PCOR |= 1<<6;	/* PTD6(F): OFF */
			PTD->PCOR |= 1<<7;	/* PTD7(G): OFF */
			break;
		case 2:	/* 2: A B D E G */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PCOR |= 1<<3;	/* PTD3(C): OFF */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PSOR |= 1<<5;	/* PTD5(E): ON */
			PTD->PCOR |= 1<<6;	/* PTD6(F): OFF */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 3:	/* 3: A B C D G */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PCOR |= 1<<6;	/* PTD6(F): OFF */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 4:	/* 4: B C F G */
			PTD->PCOR |= 1<<1;	/* PTD1(A): OFF */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PCOR |= 1<<4;	/* PTD4(D): OFF */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 5:	/* 5: A C D F G */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PCOR |= 1<<2;	/* PTD2(B): OFF */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 6:	/* 6: A C D E F G */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PCOR |= 1<<2;	/* PTD2(B): OFF */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PSOR |= 1<<5;	/* PTD5(E): ON */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 7:	/* 7: A B C */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PCOR |= 1<<4;	/* PTD4(D): OFF */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PCOR |= 1<<6;	/* PTD6(F): OFF */
			PTD->PCOR |= 1<<7;	/* PTD7(G): OFF */
			break;
		case 8:	/* 8: A B C D E F G (모두 ON) */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PSOR |= 1<<4;	/* PTD4(D): ON */
			PTD->PSOR |= 1<<5;	/* PTD5(E): ON */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		case 9:	/* 9: A B C F G */
			PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
			PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
			PTD->PSOR |= 1<<3;	/* PTD3(C): ON */
			PTD->PCOR |= 1<<4;	/* PTD4(D): OFF */
			PTD->PCOR |= 1<<5;	/* PTD5(E): OFF */
			PTD->PSOR |= 1<<6;	/* PTD6(F): ON */
			PTD->PSOR |= 1<<7;	/* PTD7(G): ON */
			break;
		default:
			PTD->PCOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;	/* 모두 OFF */
			break;
	}
}

void Seg_out (int number)
{
	int d1000, d100, d10, d1;
	
	d1000 = (number / 1000) % 10;	/* 천의 자리 추출 */
	d100 = (number / 100) % 10;		/* 백의 자리 추출 */
	d10 = (number / 10) % 10;		/* 십의 자리 추출 */
	d1 = number % 10;				/* 일의 자리 추출 */
	
	/* 천의 자리 출력 */
	num(d1000);
	PTD->PSOR |= 1<<10;	/* PTD10(COM3): ON */
	PTD->PCOR |= 1<<11;	/* PTD11(COM4): OFF */
	PTD->PCOR |= 1<<8;	/* PTD8(COM1): OFF */
	PTD->PCOR |= 1<<9;	/* PTD9(COM2): OFF */
	delay_ms(2);
	
	/* 백의 자리 출력 */
	num(d100);
	PTD->PCOR |= 1<<10;	/* PTD10(COM3): OFF */
	PTD->PSOR |= 1<<11;	/* PTD11(COM4): ON */
	PTD->PCOR |= 1<<8;	/* PTD8(COM1): OFF */
	PTD->PCOR |= 1<<9;	/* PTD9(COM2): OFF */
	delay_ms(2);
	
	/* 십의 자리 출력 */
	num(d10);
	PTD->PCOR |= 1<<10;	/* PTD10(COM3): OFF */
	PTD->PCOR |= 1<<11;	/* PTD11(COM4): OFF */
	PTD->PSOR |= 1<<8;	/* PTD8(COM1): ON */
	PTD->PCOR |= 1<<9;	/* PTD9(COM2): OFF */
	delay_ms(2);
	
	/* 일의 자리 출력 */
	num(d1);
	PTD->PCOR |= 1<<10;	/* PTD10(COM3): OFF */
	PTD->PCOR |= 1<<11;	/* PTD11(COM4): OFF */
	PTD->PCOR |= 1<<8;	/* PTD8(COM1): OFF */
	PTD->PSOR |= 1<<9;	/* PTD9(COM2): ON */
	delay_ms(2);
}

int main(void)
{
	int counter = 0;	/* 카운터 변수 초기화 */
	
	WDOG_disable();	/* 워치독 비활성화 */
	PORT_init();	/* 포트 구성 */
	SOSC_init_8MHz();	/* 8MHz 크리스탈을 위한 시스템 오실레이터 초기화 */
	SPLL_init_160MHz();	/* 8MHz SOSC를 사용하여 SPLL을 160MHz로 초기화 */
	NormalRUNmode_80MHz();	/* 클록 초기화: 80MHz 시스템클록 및 코어, 40MHz 버스, 20MHz 플래시 */
	
	while(1) /* 무한 루프 */
	{
		Seg_out(counter);	/* 현재 counter 값을 FND에 표시 */
		
		counter++;	/* counter 1씩 증가 */
		
		if (counter >= 10000)	/* counter가 10000 이상이면 리셋 */
		{
			counter = 0;
		}
		
		delay_ms(100);	/* 약 100ms 대기 (가시적인 카운팅) */
		
		if (PTC->PDIR & (1<<12))	/* Push Button ON 감지 */
		{
			counter = 0;	/* 카운터 리셋 */
		}
	}
	
	return 0;
}
