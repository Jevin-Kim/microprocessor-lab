/*
문제 4 : 
입력 : 스위치 1개
출력 : LED 8개
동작 : 스위치 OFF일 때는 좌→우로 Shift, 스위치 ON일 때는 우→좌로 Shift (0.5 sec delay)
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

int lpit0_ch0_flag_counter = 0;	/* LPIT0 타임아웃 카운터 */

void PORT_init(void) {	/* 포트 초기화 */
	/* 1. Port D (LED) 클락 인에이블 */
	PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
	
	/* 2. 입력 : 1개의 스위치 (D0) */
	/*
	NXP 내부의 스위치가 아닌, 외부 확장 보드에 있는 풀업식 스위치를 사용했다. 
	그래서 스위치 로직도 풀업 식이다. 눌렀을 때 0, 안 눌렀을 때 1
	*/
	PORTD->PCR[0] = PORT_PCR_MUX(1);	/* MUX를 1로 하여 GPIO 모드로 설정 */
	PTD->PDDR &= ~(1 << 0);				/* 0을 써서 입력 방향으로 설정 */
	
	/* 3. 출력 : 8개의 LED (D1~D8) */
	for (int n = 1; n <= 8; n++) {	/* for 문을 써서 가독성을 높였다 */
		PORTD->PCR[n] = PORT_PCR_MUX(1);	/* MUX를 1로 하여 GPIO 모드로 설정 */
		PTD->PDDR |= (1 << n);				/* 1을 써서 출력 방향으로 설정 */
		PTD->PSOR |= (1 << n);				/* 초기 상태를 1로 만들어 LED 끄기 */
	}
}

void WDOG_disable(void)
{
	WDOG->CNT = 0xD928C520;		/* 워치독 잠금 해제 */
	WDOG->TOVAL = 0x0000FFFF;	/* 최대 타임아웃 값 */
	WDOG->CS = 0x00002100;		/* 워치독 비활성화 */
}

void LPIT0_init(uint32_t delay)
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
	LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;	/* DBG_EN-0: 디버그 모드에서 타이머 채널 정지 */
										/* DOZE_EN=0: DOZE 모드에서 타이머 채널 정지 */
										/* SW_RST=0: SW 리셋이 타이머 채널, 레지스터를 리셋하지 않음 */
										/* M_CEN=1: 모듈 클록 활성화 (다른 LPIT0 레지스터 작성 허용) */

	timeout = delay * 40000;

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

void delay_ms(volatile int ms)
{
	LPIT0_init(ms);	/* LPIT0 초기화 */
	while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0)	/* LPIT0 CH0 플래그 대기 */
		lpit0_ch0_flag_counter++;	/* LPIT0 타임아웃 카운터 증가 */
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;	/* LPIT0 타이머 플래그 0 제거 */
}

int fun_Detective_Switch(int SW_pin)
{
	/*
	SW_pin이 눌러졌는지를 감시한다.
	눌러진 상태이면 1을 리턴한다.
	*/
	if (!(PTD->PDIR & (1 << SW_pin))) {
		return 1;	/* 눌러지면 1 */
	} else {
		return 0;	/* 안눌러지면 0 */
	}
}

int main(void)
{
	WDOG_disable();	/* 워치독 강제 리셋 방지 */
	
	/* 시스템 클럭 초기화 */
	SOSC_init_8MHz();
	SPLL_init_160MHz();
	NormalRUNmode_80MHz();
	
	PORT_init();	/* 포트 초기화 실행 */
	
	while (1) {	/* 무한 루프 */
		if (fun_Detective_Switch(0)) {	/* 스위치가 ON(눌러진) 상태 */
			/* 우→좌 Shift */
			for (int n = 8; n >= 1; n--) {
				if (n < 8) {
					PTD->PSOR |= (1 << (n + 1));	/* 다음 LED 끄기 */
				} else {
					PTD->PSOR |= (1 << 1);	/* 처음에는 첫 번째 LED(D1) 끄기 */
				}
				
				PTD->PCOR |= (1 << n);	/* 현재 LED 켜기 */
				delay_ms(500);	/* 0.5초 지연 */
			}
		} else {	/* 스위치가 OFF(안눌러진) 상태 */
			/* 좌→우 Shift */
			for (int n = 1; n <= 8; n++) {
				if (n > 1) {
					PTD->PSOR |= (1 << (n - 1));	/* 이전 LED 끄기 */
				} else {
					PTD->PSOR |= (1 << 8);	/* 처음에는 마지막 LED(D8) 끄기 */
				}
				
				PTD->PCOR |= (1 << n);	/* 현재 LED 켜기 */
				delay_ms(500);	/* 0.5초 지연 */
			}
		}
	}

	return 0;
}
