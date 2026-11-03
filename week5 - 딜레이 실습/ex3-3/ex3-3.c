/*
문제 3 : 
입력 : 없음
출력 : LED 8개
동작 : 8개 LED를 순차적으로 shift 시키기 (0.5 sec delay)
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

int lpit0_ch0_flag_counter = 0;	/* LPIT0 타임아웃 카운터 */

void PORT_init(void) {	/* 포트 초기화 */
	/* 1. Port D (LED) 클락 인에이블 */
	PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
	
	/* 2. 출력 : 8개의 LED (D1~D8) */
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

int main(void)
{
	WDOG_disable();	/* 워치독 강제 리셋 방지 */
	
	/* 시스템 클럭 초기화 */
	SOSC_init_8MHz();
	SPLL_init_160MHz();
	NormalRUNmode_80MHz();
	
	PORT_init();	/* 포트 초기화 실행 */
	
	while (1) {	/* 무한 루프 */
		for (int n = 1; n <= 8; n++) {	/* 8개 LED를 순차적으로 점등 */
			if (n > 1) {
				PTD->PSOR |= (1 << (n - 1));	/* 이전 LED 끄기 */
			} else {
				PTD->PSOR |= (1 << 8);	/* 처음에는 마지막 LED(D8) 끄기 */
			}
			
			PTD->PCOR |= (1 << n);	/* 현재 LED 켜기 */
			delay_ms(500);	/* 0.5초 지연 */
		}
	}

	return 0;
}
