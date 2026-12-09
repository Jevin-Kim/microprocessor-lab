# 마이크로프로세서 실습 코드 모음 (week1~7)

오픈북 실기시험 대비용. `week1`~`week7` 폴더에 있는 C 코드를 한 파일에 모았다.

**수록 범위 / 제외 항목**

- week1, week2: C 코드 없음 (week2는 강의 개요 txt만 있음)
- week4: `수업자료-3/실험2/test_led.c`가 week3 코드와 완전히 동일 → 중복 제외
- week5 `03분반_1조/`: ex3-p1.c, ex3-p2.c가 각각 `ex3-p1/ex-p1.c`, `ex3-p2/ex3-p2.c`와 완전히 동일 → 중복 제외
- Keil RTE 자동생성 파일(`system_S32K144*.c`)과 벤더 제공 `device_registers.h`는 실험 로직과 무관 → 제외
- 모든 코드는 원본 파일 그대로(UTF-8) 수록

---

## 목차

- **공통 파일 (모든 실험 프로젝트에 동일하게 포함)**
  - clocks_and_modes.h — SOSC_init_8MHz / SPLL_init_160MHz / NormalRUNmode_80MHz 선언부
  - clocks_and_modes.c — 시스템 클럭 초기화 함수 구현부 (모든 주차에서 내용 동일)
- **실험 2 — LED 제어 (week3, 레지스터 주소 직접 매크로 정의)**
  - test_led.h — PCC/PORT/GPIO 레지스터 주소 매크로
  - test_led.c — SW2 누르면 Blue LED ON (week4 수업자료-3의 동명 파일과 내용 동일)
- **실험 3 — 딜레이 (week5)**
  - ex3-1.c — 스위치 5개(D1~D5) → LED 5개(D6~D10) 1:1 대응
  - ex3-3.c — 문제 3: LED 8개 순차 shift, 0.5초 간격
  - ex3-4.c — 문제 4: 스위치 OFF면 좌→우, ON이면 우→좌 shift
  - ex-p1.c (ex3-p1) — 문제 1: 버튼 누르면 LED 2개 300ms 완전 점멸, 안 누르면 600ms 교대 점멸 (03분반_1조 제출본과 동일)
  - ex3-p2.c — 문제 2: 눌린 버튼 홀수개면 100ms, 짝수개면 500ms LED 점멸 (03분반_1조 제출본과 동일)
- **실험 4 — 7세그먼트 (week6)**
  - ex4-1.c — 실습 1: 2자리 숫자 94 표시 (동작 확인 완료)
  - ex4-2.c — 실습 2: 4자리 숫자 1234 표시 (동작 확인 완료)
  - ex4-3.c — 실습 3: 버튼 OFF시 94, ON시 00 표시 (동작 확인 완료)
  - ex4-4.c — 실습 4: 초시계 0000→9999, 버튼 ON시 리셋 (※ 동작 확인 안 된 코드)
- **실험 5 — 키패드 (week7)**
  - ex5-1.c — 키 5번 → 부저 ON, 키 3번 → 빨간 LED ON
  - e5-2.c (ex5-2) — 키패드 입력 번호를 7세그먼트에 출력
  - ex5-3.c — 키패드 입력 순서대로 최대 4자리 세그먼트 출력
  - ex5-4.c — ex5-3 + 4444 입력 시 부저 울림 (개인 추가 과제)

---

## 공통 파일 (모든 실험 프로젝트에 동일하게 포함)

### clocks_and_modes.h

> SOSC_init_8MHz / SPLL_init_160MHz / NormalRUNmode_80MHz 선언부  
> 원본: `week5 - 딜레이 실습\ex3-p1\clocks_and_modes.h`

```c
/*
 * Copyright (c) 2014 - 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2016 - 2018, NXP.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY NXP "AS IS" AND ANY EXPRESSED OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL NXP OR ITS CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef CLOCKS_AND_MODES_H_
#define CLOCKS_AND_MODES_H_

void SOSC_init_8MHz (void);
void SPLL_init_160MHz (void);
void NormalRUNmode_80MHz (void);

#endif /* CLOCKS_AND_MODES_H_ */
```

### clocks_and_modes.c

> 시스템 클럭 초기화 함수 구현부 (모든 주차에서 내용 동일)  
> 원본: `week5 - 딜레이 실습\ex3-p1\clocks_and_modes.c`

```c
/*
 * Copyright (c) 2014 - 2016, Freescale Semiconductor, Inc.
 * Copyright (c) 2016 - 2018, NXP.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY NXP "AS IS" AND ANY EXPRESSED OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL NXP OR ITS CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "device_registers.h"	/* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"

void SOSC_init_8MHz(void)
{
	/*!
	 * SOSC Initialization (8 MHz):
	 * ===================================================
	 */
	SCG->SOSCDIV = SCG_SOSCDIV_SOSCDIV1(1)|
				   SCG_SOSCDIV_SOSCDIV2(1);  	/* SOSCDIV1 & SOSCDIV2 =1: divide by 1 		*/
	SCG->SOSCCFG  =	SCG_SOSCCFG_RANGE(2)|		/* Range=2: Medium freq (SOSC betw 1MHz-8MHz) 	*/
					SCG_SOSCCFG_EREFS_MASK;		/* HGO=0:   Config xtal osc for low power 		*/
  	  	  	  	  	  	  	  	  	  	  	  	/* EREFS=1: Input is external XTAL 			*/

  while(SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK); 	/* Ensure SOSCCSR unlocked 							*/
  SCG->SOSCCSR = SCG_SOSCCSR_SOSCEN_MASK; 		/* LK=0:          SOSCCSR can be written 				*/
												/* SOSCCMRE=0:    OSC CLK monitor IRQ if enabled 		*/
												/* SOSCCM=0:      OSC CLK monitor disabled 			*/
												/* SOSCERCLKEN=0: Sys OSC 3V ERCLK output clk disabled */
												/* SOSCLPEN=0:    Sys OSC disabled in VLP modes 		*/
												/* SOSCSTEN=0:    Sys OSC disabled in Stop modes 		*/
												/* SOSCEN=1:      Enable oscillator 					*/

while(!(SCG->SOSCCSR & SCG_SOSCCSR_SOSCVLD_MASK));	/* Wait for sys OSC clk valid */
}

void SPLL_init_160MHz(void)
{
	/*!
	 * SPLL Initialization (160 MHz):
	 * ===================================================
	 */
  while(SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK); 	/* Ensure SPLLCSR unlocked 				*/
  SCG->SPLLCSR &= ~SCG_SPLLCSR_SPLLEN_MASK;  	/* SPLLEN=0: SPLL is disabled (default) 	*/

  SCG->SPLLDIV |= 	SCG_SPLLDIV_SPLLDIV1(2)|	/* SPLLDIV1 divide by 2 */
					SCG_SPLLDIV_SPLLDIV2(3);  	/* SPLLDIV2 divide by 4 */

  SCG->SPLLCFG = SCG_SPLLCFG_MULT(24);			/* PREDIV=0: Divide SOSC_CLK by 0+1=1 		*/
  	  	  	  	  	  	  	  	  	  	  		/* MULT=24:  Multiply sys pll by 4+24=40 	*/
										  		/* SPLL_CLK = 8MHz / 1 * 40 / 2 = 160 MHz 	*/

  while(SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK); 	/* Ensure SPLLCSR unlocked 						*/
  SCG->SPLLCSR |= SCG_SPLLCSR_SPLLEN_MASK; 		/* LK=0:        SPLLCSR can be written 			*/
                             	 	 	 		/* SPLLCMRE=0:  SPLL CLK monitor IRQ if enabled 	*/
                             	 	 	 	 	/* SPLLCM=0:    SPLL CLK monitor disabled 			*/
                             	 	 	 	 	/* SPLLSTEN=0:  SPLL disabled in Stop modes 		*/
                             	 	 	 	 	/* SPLLEN=1:    Enable SPLL 						*/

  while(!(SCG->SPLLCSR & SCG_SPLLCSR_SPLLVLD_MASK)); /* Wait for SPLL valid */
}

void NormalRUNmode_80MHz (void)
{
/*! Slow IRC is enabled with high range (8 MHz) in reset.
 *	Enable SIRCDIV2_CLK and SIRCDIV1_CLK, divide by 1 = 8MHz
 *  asynchronous clock source.
 * ==========================================
*/
	SCG->SIRCDIV = SCG_SIRCDIV_SIRCDIV1(1)
				 | SCG_SIRCDIV_SIRCDIV2(1);

/*!
 *  Change to normal RUN mode with 8MHz SOSC, 80 MHz PLL:
 *  ====================================================
 */
  SCG->RCCR=SCG_RCCR_SCS(6)      /* Select PLL as clock source 								*/
    |SCG_RCCR_DIVCORE(0b01)      /* DIVCORE=1, div. by 2: Core clock = 160/2 MHz = 80 MHz 		*/
    |SCG_RCCR_DIVBUS(0b01)       /* DIVBUS=1, div. by 2: bus clock = 40 MHz 					*/
    |SCG_RCCR_DIVSLOW(0b10);     /* DIVSLOW=2, div. by 2: SCG slow, flash clock= 26 2/3 MHz	*/

  while (((SCG->CSR & SCG_CSR_SCS_MASK) >> SCG_CSR_SCS_SHIFT ) != 6) {}	/* Wait for sys clk src = SPLL */
}
```

---

## 실험 2 — LED 제어 (week3, 레지스터 주소 직접 매크로 정의)

### test_led.h

> PCC/PORT/GPIO 레지스터 주소 매크로  
> 원본: `week3 - c 코드로 LED 불키기\test_led.h`

```c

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
```

### test_led.c

> SW2 누르면 Blue LED ON (week4 수업자료-3의 동명 파일과 내용 동일)  
> 원본: `week3 - c 코드로 LED 불키기\test_led.c`

```c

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
```

---

## 실험 3 — 딜레이 (week5)

### ex3-1.c

> 스위치 5개(D1~D5) → LED 5개(D6~D10) 1:1 대응  
> 원본: `week5 - 딜레이 실습\ex3-1\ex3-1.c`

```c
#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.

void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
		// 2. 입력 : 5개의 스위치 (D1~5)
	for (int n=1; n<=5; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
		PTD->PDDR &= ~(1<<n);          		// 0을 써서 입력 방향으로 설정. <&= ~(1<<핀번호) 형태이다.> 암기*/
	}

	// 3. 출력 : 5개의 LED (D6,7,8,9,10)
	for (int n=6; n<=10; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<n);          		// 1을 써서 출력 방향으로 설정. |= (1<<핀번호) 형태이다.> 암기
		PTD->PSOR |= (1<<n);              // 초기 상태를 1로 만들어 LED 끄기 
	}		
		
}

void control_led_by_switch(int n, int m) {
    /* n: 스위치 핀 번호 (Port D)
       m: LED 핀 번호 (Port D) */
    if(!(PTD->PDIR & (1 << n))) {
        PTD->PCOR |= (1 << m);  /* 스위치가 눌리면 LED 켜기 */
    } else {
        PTD->PSOR |= (1 << m);  /* 스위치를 떼면 LED 끄기 */
    }
}

int main(void) {
  PORT_init(); 
	while(1){
		control_led_by_switch(1, 6);
		control_led_by_switch(2, 7);
		control_led_by_switch(3, 8);
		control_led_by_switch(4, 9);
		control_led_by_switch(5, 10);
	}

    return 0;
}
```

### ex3-3.c

> 문제 3: LED 8개 순차 shift, 0.5초 간격  
> 원본: `week5 - 딜레이 실습\ex3-3\ex3-3.c`
> 
> ⚠️ **주의**: 이 코드는 AI가 작성한 코드입니다. 로직이 100% 검증되지 않았으므로 사용 시 주의하세요.

```c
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
	while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}	/* LPIT0 CH0 플래그 대기 - ⚠️ 수정: 루프 본문이 비어있음, 카운터는 루프 밖 */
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
```

### ex3-4.c

> 문제 4: 스위치 OFF면 좌→우, ON이면 우→좌 shift  
> 원본: `week5 - 딜레이 실습\ex3-4\ex3-4.c`

```c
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
	while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}	/* LPIT0 CH0 플래그 대기 - ⚠️ 수정: 루프 본문이 비어있음, 카운터는 루프 밖 */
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
```

### ex-p1.c (ex3-p1)

> 문제 1: 버튼 누르면 LED 2개 300ms 완전 점멸, 안 누르면 600ms 교대 점멸 (03분반_1조 제출본과 동일)  
> 원본: `week5 - 딜레이 실습\ex3-p1\ex-p1.c`

```c
/*
문제 1 : 
입력 : 푸쉬 버튼 1개 출력 ㅣ LED 2ro
동작 : 푸쉬버튼 눌러지면 300ms마다 한 번 씩 LED1-2를 완전 점멸하고, 눌러지지 않으면 600ms마다 한번 점멸 교대하라
*/

#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.
#include "clocks_and_modes.h"	//타이머 헤더파일. 함수 구현부가 .c 파일에 있어서 반드시 .h와 .c 모두 풀더 안에 넣어 둬야 한다.

int lpit0_ch0_flag_counter = 0;	/* LPIT0 timeout counter */

void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
	// 2. 입력 : 1개의 푸쉬 버튼 D1
			/*
			나는 NXP 내부의 스위치가 아닌, 외부 확장 보드에 있는 풀업식 스위치를 사용했다. 
			그래서 스위치 로직도 풀업 식이다. 눌렀을 때 0, 안 눌렀을 때 1
			*/

    PORTD->PCR[1] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
		PTD->PDDR &= ~(1<<1);          		// 0을 써서 입력 방향으로 설정. 

	// 3. 출력 : 2개의 LED (D2,3)
	for (int n=2; n<=3; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<n);          		// 1을 써서 출력 방향으로 설정. 
		PTD->PSOR |= (1<<n);              // 초기 상태를 1로 만들어 LED 끄기 
	}		
		
}


void WDOG_disable (void)
{
  WDOG->CNT = 0xD928C520;	/* Unlock watchdog 		*/
  WDOG->TOVAL = 0x0000FFFF;	/* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;	/* Disable watchdog 		*/
}

void LPIT0_init (uint32_t delay)
{
  uint32_t timeout;
   /*!
    * LPIT Clocking:
    * ==============================
    */
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);	/* Clock Src = 6 (SPLL2_DIV2_CLK)*/
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;	/* Enable clk to LPIT0 regs       */

  /*!
   * LPIT Initialization:
   */
  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;	/* DBG_EN-0: Timer chans stop in Debug mode */
                                      /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                      /* SW_RST=0: SW reset does not reset timer chans, regs */
                                      /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout = delay*40000;
	
  LPIT0->TMR[0].TVAL = timeout;	/* Chan 0 Timeout period: 40M clocks */
  LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_ms (volatile int ms)
{
  LPIT0_init(ms);	/* Initialize PIT0 for 1 second timeout  */
  while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) /* Wait for LPIT0 CH0 Flag */
  lpit0_ch0_flag_counter++;	/* Increment LPIT0 timeout counter */
  LPIT0->MSR |= LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void fun_PUSH_300ms_flash(void){ //눌렀을 때 완전 점멸 기능 구현
  //LED 완전 점등
		PTD->PCOR |= (1 << 2);  
		PTD->PCOR |= (1 << 3); 
	delay_ms(300);		//300ms 지연
	//LED 완전 소등
		PTD->PSOR |= (1<<2);
		PTD->PSOR |= (1<<3);		
	delay_ms(300);		//300ms 지연

}

void fun_NO_PUSH_600ms_flash(void){ //땠을 때 점멸 교대 기능 구현
  //LED 교차 점등 패턴 1
		PTD->PCOR |= (1 << 2);  
		PTD->PSOR |= (1 << 3); 
	delay_ms(600);		//600ms 지연
	//LED 교차 점등 패턴 2
		PTD->PSOR |= (1<<2);
		PTD->PCOR |= (1<<3);		
	delay_ms(600);		//600ms 지연

}

int main(void) {	
	WDOG_disable(); //워치독 강제 리셋 방지
	
	//시스템 클럭 초기화
	SOSC_init_8MHz();      
  SPLL_init_160MHz();    
  NormalRUNmode_80MHz();
	
  PORT_init(); //포트 초기화 실행
	
		while(1){
			if(!(PTD->PDIR & (1 << 1))) { //누르면 완전 점멸
				fun_PUSH_300ms_flash();
			}
			else
				fun_NO_PUSH_600ms_flash(); //안 누르면 교차 점멸
		}

    return 0;
}
```

### ex3-p2.c

> 문제 2: 눌린 버튼 홀수개면 100ms, 짝수개면 500ms LED 점멸 (03분반_1조 제출본과 동일)  
> 원본: `week5 - 딜레이 실습\ex3-p2\ex3-p2.c`

```c
/*
문제 2 : 
입력 : 푸쉬 버튼 5개 출력 ㅣ LED 1개
동작 : 눌러진 푸쉬버튼이 홀수개이면 100ms마다 한번씩 LED 점멸, 짝수개이면 500ms마다 한 번 씩 led 점멸
*/

#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.
#include "clocks_and_modes.h"	//타이머 헤더파일. 함수 구현부가 .c 파일에 있어서 반드시 .h와 .c 모두 풀더 안에 넣어 둬야 한다.

//전역변수
int lpit0_ch0_flag_counter = 0;	/* LPIT0 timeout counter */
int cnt = 0;	//PUSH 버튼 카운트 
void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
	// 2. 입력 : 5개의 푸쉬 버튼 D1~5
		/*
		나는 NXP 내부의 스위치가 아닌, 외부 확장 보드에 있는 풀업식 스위치를 사용했다. 
		그래서 스위치 로직도 풀업 식이다. 눌렀을 때 0, 안 눌렀을 때 1
		*/
		for (int n=1; n<=5; n++) { //for 문을 써서 가독성을 높였다.
				PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
				PTD->PDDR &= ~(1<<n);          		// 0을 써서 입력 방향으로 설정. <&= ~(1<<핀번호) 형태이다.> 암기*/
			}
 
	// 3. 출력 : 1개의 LED (D6)
    PORTD->PCR[6] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<6);          		// 1을 써서 출력 방향으로 설정. 
		PTD->PSOR |= (1<<6);              // 초기 상태를 1로 만들어 LED 끄기 
	
		
}


void WDOG_disable (void)
{
  WDOG->CNT = 0xD928C520;	/* Unlock watchdog 		*/
  WDOG->TOVAL = 0x0000FFFF;	/* Maximum timeout value 	*/
  WDOG->CS = 0x00002100;	/* Disable watchdog 		*/
}

void LPIT0_init (uint32_t delay)
{
  uint32_t timeout;
   /*!
    * LPIT Clocking:
    * ==============================
    */
  PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);	/* Clock Src = 6 (SPLL2_DIV2_CLK)*/
  PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;	/* Enable clk to LPIT0 regs       */

  /*!
   * LPIT Initialization:
   */
  LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;	/* DBG_EN-0: Timer chans stop in Debug mode */
                                      /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                      /* SW_RST=0: SW reset does not reset timer chans, regs */
                                      /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

  timeout = delay*40000;
	
  LPIT0->TMR[0].TVAL = timeout;	/* Chan 0 Timeout period: 40M clocks */
  LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_ms (volatile int ms)
{
  LPIT0_init(ms);	/* Initialize PIT0 for 1 second timeout  */
  while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) /* Wait for LPIT0 CH0 Flag */
  lpit0_ch0_flag_counter++;	/* Increment LPIT0 timeout counter */
  LPIT0->MSR |= LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void fun_flash_LED(int ms, int LED_pin){ //ms초 동안 LED_pin를dmf 점멸시키는 기능 함수
		PTD->PCOR |= (1 << LED_pin);  // LED 켜기 
	delay_ms(ms);		//300ms 지연
		PTD->PSOR |= (1 << LED_pin);  // LED 끄기 
	delay_ms(ms);		//300ms 지연
}


int fun_Detective_Switch(int SW_pin) { 
	/*
	SW_pin이 눌러졌는지를 감시한다. 
	눌러진 상탸이면 1을 리턴하는데, 굳이 void가 아닌, int 리턴형태로 선언한 이유는
	논 인터럽트 방식으로 인해 발생할지도 모르는 딜레이로 인한 오작동을 방지하기 위한 것이다.
	*/
	 if(!(PTD->PDIR & (1 << SW_pin))) {
        return 1; //눌러지면 1
	 }
	else{
				return 0; //안눌러지면 0
		 }
	 }

int tf_holsu (int n1,int n2,int n3,int n4, int n5) {
	/*
	(n1+n2+n3+n4+n5)가 홀수면 1(T), 짝수면 0(F)를 반환한다. 
	메인 루프의 if 문 조건식에 쓰이는 함수이자, fun_Detective_Switch를 호출하는 함수이다.
	다소 스파게티 코드가 된 감이 있지만 가독성 면에서 이득이 있다고 생각하여 별개의 함수로서 분리하였다.
	*/
	int Detective_Switch_nunber = fun_Detective_Switch(n1) + fun_Detective_Switch(n2) + fun_Detective_Switch(n3) +fun_Detective_Switch(n4) + fun_Detective_Switch(n5);
	if (Detective_Switch_nunber%2==1) {
		return 1;
	}
	else {
		return 0;
	}
}
	
int main(void) {	
	WDOG_disable(); //워치독 강제 리셋 방지
	
	//시스템 클럭 초기화
	SOSC_init_8MHz();      
  SPLL_init_160MHz();    
  NormalRUNmode_80MHz();
	
  PORT_init(); //포트 초기화 실행
	
		while(1){
			if(tf_holsu(1,2,3,4,5)) { 
				fun_flash_LED(100, 6); //홀수이면 100ms
			}
			else
				fun_flash_LED(500, 6); //짝수이면 500ms
		}

    return 0;
}
```

---

## 실험 4 — 7세그먼트 (week6)

### ex4-1.c

> 실습 1: 2자리 숫자 94 표시 (동작 확인 완료)  
> 원본: `week6 - 세그먼트 실습\ex4-1\ex4-1.c`

```c
#include "device_registers.h"
#include "clocks_and_modes.h"

/* 
실습문제 1
GPIO에 7-segment 연결
변수 선언 및 설정 후 숫자 94 표시 
- 교수님께서 제공한 ‘실습1_FND_94.txt’ 코드를 그대로 사용했다.
- 동작 확인 완료 <26.10.06 / 15:13>
*/
int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */


void LPIT0_init (uint32_t delay)
{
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

void delay_ms (volatile int ms){
   LPIT0_init(ms);           /* Initialize PIT0 for 1 second timeout  */
   while (0 == (LPIT0->MSR &  0x01/*LPIT_MSR_TIF0_MASK*/)) {} /* Wait for LPIT0 CH0 Flag */
               lpit0_ch0_flag_counter++;         /* Increment LPIT0 timeout counter */
               LPIT0->MSR |= 0x00;//............LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}

void PORT_init (void)
{
     /*
      * ===============PORTE SEGMENT=====================
      */
     PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */
     PTD->PDDR |= 1<<1| 1<<2| 1<<3| 1<<4| 1<<5| 1<<6| 1<<7;   /* Port D1-D7: Data Direction= output (default) */
     PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
     PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
     PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
     PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
     PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
     PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
     PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

     PTD->PDDR |=1<<10|1<<11; /* Port D10-D11: Data Direction= output (default) */
     PORTD->PCR[10] = PORT_PCR_MUX(1); /* Port D10: MUX = GPIO */
     PORTD->PCR[11] = PORT_PCR_MUX(1); /* Port D11: MUX = GPIO */
}

void num (int nom){
	/*
	 	   A
		ㅡㅡㅡㅡㅡ
	      ㅣ	    ㅣ
	 F ㅣ	    ㅣB
	      ㅣ    G  ㅣ
	      ㅡㅡㅡㅡㅡㅡ
	      ㅣ	    ㅣ
	  Eㅣ	    ㅣC
	      ㅣ	    ㅣ
	      ㅡㅡㅡㅡㅡㅡ    ㅇ DOT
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

void Seg_out(int number){
   int j;
   int d10, d1;

                    d10 = number % 100/10;
                    d1 = number % 10;

                           for( j = 0 ; j < 10 ; j++){

                        //10
                        num(d10);
                        PTD-> PSOR |= 1<<10;
                        PTD-> PCOR |= 1<<11;
                        delay_ms(2);

                        // 1
                        num(d1);
                        PTD-> PCOR |= 1<<10;
                        PTD-> PSOR |= 1<<11;
                        delay_ms(2);

                        }


}


int main(void)
{
   int count = 94;

   PORT_init();            /* Configure ports */
   SOSC_init_8MHz();       /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   while(1){

      Seg_out(count);

   }
}
```

### ex4-2.c

> 실습 2: 4자리 숫자 1234 표시 (동작 확인 완료)  
> 원본: `week6 - 세그먼트 실습\ex4-2\ex4-2.c`

```c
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
```

### ex4-3.c

> 실습 3: 버튼 OFF시 94, ON시 00 표시 (동작 확인 완료)  
> 원본: `week6 - 세그먼트 실습\ex4-3\ex4-3.c`

```c
/* 
실습문제 3
Push button을 이용하여 
OFF시 94표시, ON시 00표시
- 동작 확인 완료 : <26.10.06 15:54>
*/

#include "device_registers.h" //표준 헤더파일.
#include "clocks_and_modes.h" //클럭 활성화 헤더파일 
/* "clocks_and_modes.h" 종속
- void LPIT0_init (uint32_t delay)
- void delay_ms (volatile int ms)/
*/

int lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */

void LPIT0_init (uint32_t delay) //delay_ms() 함수 사용을 위한 레지스터 초기화
{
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
         PTD->PDDR |=1<<10|1<<11; 
           PORTD->PCR[10] = PORT_PCR_MUX(1); /* Port D10: MUX = GPIO */
           PORTD->PCR[11] = PORT_PCR_MUX(1); /* Port D11: MUX = GPIO */
  
     /* Port D12: 스위치 | 데이터 방향 = input (default) */
     // 풀업식 스위치를 사용했다. 눌렀을 때 0, 안 눌렀을 때 1
        PTD->PDDR &= ~(1<<12);   
          PORTD->PCR[12] = PORT_PCR_MUX(1); /* Port D12: MUX = GPIO */ 
  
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

void Seg_out(int number){ //매개변수(2자리수)를 2개의 세그먼트에 출력한다. (2ms로 반짝반짝) [종속함수] num (int nom)
   int j;
   int d10, d1;

                    d10 = number % 100/10;
                    d1 = number % 10;

                           for( j = 0 ; j < 10 ; j++){

                        //10
                        num(d10);
                        PTD-> PSOR |= 1<<10;
                        PTD-> PCOR |= 1<<11;
                        delay_ms(2);

                        // 1
                        num(d1);
                        PTD-> PCOR |= 1<<10;
                        PTD-> PSOR |= 1<<11;
                        delay_ms(2);

                        }


}


int main(void)
{

   PORT_init();            /* Configure ports */
   SOSC_init_8MHz();       /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   while(1){
     if(!(PTD->PDIR & (1 << 12))) { // 스위치가 눌리면
      Seg_out(00);  //00 표시 
    } else {                       // 스위치가 때지면
      Seg_out(94);  //94 표시
      
    }
   }
}
```

### ex4-4.c

> 실습 4: 초시계 0000→9999, 버튼 ON시 리셋 (※ 동작 확인 안 된 코드)  
> 원본: `week6 - 세그먼트 실습\ex4-4\ex4-4.c`

```c
/* 
실습문제 4
초시계 프로그램 작성 및 실행,
push button ‘ON’시 리셋
0000 → 0001 → … →9999
- 동작 확인 x : <26.10.06 xx:xx>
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

     /* Port D10-D13: n번째 세그먼트의 전원 | 데이터 방향 = output (default) */
     /* 번호읽기 편하게 하기 위해서 강의자료에 기입된 것과 포트 순서를 바꾸었다. 이 곳부터는 각주를 참조해라. */
         PTD->PDDR |=1<<10|1<<11|1<<12|1<<13; 
           PORTD->PCR[10] = PORT_PCR_MUX(1); /* com6 천의 자릿수     Port D10: MUX = GPIO */
           PORTD->PCR[11] = PORT_PCR_MUX(1); /* com5 백의 자릿수     Port D11: MUX = GPIO */
           PORTD->PCR[12] = PORT_PCR_MUX(1); /* com4 십의 자릿수     Port D12: MUX = GPIO */
           PORTD->PCR[13] = PORT_PCR_MUX(1); /* com3 일의 자릿수     Port D13: MUX = GPIO */
           
     /* Port D14: 스위치 | 데이터 방향 = input (default) */
     // 풀업식 스위치를 사용했다. 눌렀을 때 0, 안 눌렀을 때 1
        PTD->PDDR &= ~(1<<14);   
          PORTD->PCR[14] = PORT_PCR_MUX(1); /* Port D14: MUX = GPIO */ 


  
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

void Seg_out_qudra(int number){ //매개변수(4자리수)를 2개의 세그먼트에 출력한다. 교수님 제공 함수의 개량판 (2ms로 반짝반짝. 1번 호출마다 80ms) [종속함수] num (int nom)
   int j;
   int d1000, d100, d10, d1;
    d1000 = number /1000;        //천의 자릿수
    d100  = number % 1000/100;    //백의 자릿수
    d10   = number % 100/10;      //십의 자릿수
    d1    = number % 10;          //일의 자릿수
   for( j = 1 ; j < 10 ; j++){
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
   
   #define timercnt 9999 //타이머 카운트 (디파인 문법 까먹지 말자)
   while(1){
     volatile int cnt = 0; //밑의 와일문을 삭제하지 마.
       while (cnt!=timercnt){
          if(!(PTD->PDIR & (1 << 14))) { // 스위치가 눌리면
            Seg_out_qudra(0000);
            break; 
            //와일문을 탈출하면 cnt가 0이 되겠지? 눌려있는 동안엔 계속 if 문으로 들어올거고. 이게 인터럽트 안쓰고 최속의 스위치 반응 속도를 확보하는 최선의 방법 아닐까?
          }else{  // 스위치가 안 눌리면
            for (int i=0; i<=12; i++) { 
              /*Seg_out_qudra(cnt)는 1초 호출하면 약 80ms를 소요해. 
              난 1초에 1번 카운트를 올리고 싶어. 딜레이는 쓰면 안돼. 그러면 잔상효과가 발생하지 않아.
              80 ms * 12 = 1000ms = 1s. 
              즉, Seg_out_qudra(cnt)를 12번 호출하면 거의 정확히 1초가 맞춰진다.
              */
              Seg_out_qudra(cnt);
            }
          cnt +=1;
          }
      }
  }
}
```

---

## 실험 5 — 키패드 (week7)

### ex5-1.c

> 키 5번 → 부저 ON, 키 3번 → 빨간 LED ON  
> 원본: `week7 - 키패드 실습\week7\ex5-1\ex5-1.c`

```c
/* 실습문제 5-1
  -교수님 코드를 그대로 사용 함
  
   GPIO에 KEYPAD를 연결하고,
  ‘5’번 키 누를 때BUZZER ‘ON’, 
  ‘3’번 키 누를 때  빨간색 LED ‘ON’ 
  (“실습예제1_BUZZER_LED.txt” 예제 파일 참조)
  ➔PTD11 –BUZZER 연결
  ➔PTD15 –LED 연결
*/

#include "device_registers.h"            /* include peripheral declarations S32K144 */
#include "clocks_and_modes.h"

uint32_t lpit0_ch0_flag_counter = 0; /*< LPIT0 timeout counter */

void PORT_init(void) //포트 초기화
{
   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;  /* Enable clock for PORT D */
   PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK;  /* Enable clock for PORT E */

  /*
   * ===============[PORT-D BUZZER, LED]=====================
  - 11핀 : 
   */

   PTD->PDDR |=  1<<11 | 1<<15;  /* D11, D15 for BUZZER, LED */
   
   PORTD->PCR[11] = PORT_PCR_MUX(1);   /* Port D0: MUX = GPIO  */
   PORTD->PCR[15] = PORT_PCR_MUX(1);   /* Port D0: MUX = GPIO  */

  /*
   * ===============PORT-E KEYPAD===================
   */

   PTE->PDDR &= ~((1<<0)|(1<<1)|(1<<2)|(1<<3));  /* Port E0~E3: Data Direction = input */
   PTE->PDDR |= 1<<12|1<<14|1<<15;  /* Port E12, E14-E15:  Data Direction = output */

   PORTE->PCR[0] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0); /* Port E0: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[1] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0); /* Port E1: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[2] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0); /* Port E2: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[3] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0); /* Port E3: MUX = GPIO, input filter enabled, internal pull-down enabled */

   PORTE->PCR[12] = PORT_PCR_MUX(1);   /* Port E12: MUX = GPIO  */
   PORTE->PCR[14] = PORT_PCR_MUX(1);   /* Port E14: MUX = GPIO  */
   PORTE->PCR[15] = PORT_PCR_MUX(1);   /* Port E15: MUX = GPIO  */
}

void WDOG_disable(void)
{
   WDOG->CNT = 0xD928C520;  /* Unlock watchdog */
   WDOG->TOVAL = 0x0000FFFF;  /* Maximum timeout value */
   WDOG->CS = 0x00002100;  /* Disable watchdog */
}

void LPIT0_init(uint32_t delay)
{
   uint32_t timeout;

   /*
    * LPIT Clocking:
    * ==============================
    */

   PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);  /* Clock Src = 6 (SPLL2_DIV2_CLK) */
   PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;  /* Enable clk to LPIT0 regs */

   /*
    * LPIT Initialization:
    */

   LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

   timeout = delay*40000;  // ms setting*40000 us setting *40
   LPIT0->TMR[0].TVAL = timeout;  /* Chan 0 Timeout period: 40M clocks */
   LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_ms(uint32_t ms)
{
   LPIT0_init(ms);  /* Initialize PIT0 for 1 second timeout  */
   while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  /* Clear LPIT0 timer flag 0 */
}

uint32_t KeyScan(void)
{
   uint32_t Dtime = 10;
   uint32_t Kbuff = 0;
   
   PTE->PCOR |= 1<<12 | 1<<14 | 1<<15;

   PTE->PSOR |= 1<<12;
   delay_ms(Dtime);
   if(PTE->PDIR &(1<<0)) Kbuff = 1;  //1
   if(PTE->PDIR &(1<<1)) Kbuff = 4;  //4
   if(PTE->PDIR &(1<<2)) Kbuff = 7;  //7
   if(PTE->PDIR &(1<<3)) Kbuff = 11;  //*
   PTE->PCOR |= 1<<12;

   PTE->PSOR |= 1<<14;
   delay_ms(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff = 2;  //2
   if(PTE->PDIR & (1<<1)) Kbuff = 5;  //5
   if(PTE->PDIR & (1<<2)) Kbuff = 8;  //8
   if(PTE->PDIR & (1<<3)) Kbuff = 0;  //0
   PTE->PCOR |= 1<<14;

   PTE->PSOR |= 1<<15;
   delay_ms(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff = 3;  //3
   if(PTE->PDIR & (1<<1)) Kbuff = 6;  //6
   if(PTE->PDIR & (1<<2)) Kbuff = 9;  //9
   if(PTE->PDIR & (1<<3)) Kbuff = 12;  //#
   PTE->PCOR |= 1<<15;

   return Kbuff;
}

int main(void)
{
   WDOG_disable();/* Disable Watchdog in case it is not done in startup code */
   PORT_init();            /* Configure ports */
   SOSC_init_8MHz();       /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();     /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   uint32_t key;
	 
   while(1)
   {
     key = KeyScan();

     if (key == 5) 
        PTD->PSOR |= 1<<11;  /* Buzzor on */
     else if (key == 3) 
        PTD->PCOR |= 1<<15;  /* Built-in Red LED on */
     else
     {
        PTD->PCOR |= 1<<11; /* Buzzor off */
        PTD->PSOR |= 1<<15; /* Red LED off */
     }
   }
}
```

### e5-2.c (ex5-2)

> 키패드 입력 번호를 7세그먼트에 출력  
> 원본: `week7 - 키패드 실습\week7\ex5-2\e5-2.c`

```c

/*
5-2번 예제
KEYPAD에 입력한 번호 7-segment에 
출력
(“실습예제2_Just_One_Segment.txt”예제 파일 참조
*/
#include "device_registers.h"
#include "clocks_and_modes.h"

uint32_t lpit0_ch0_flag_counter = 0;  /* LPIT0 timeout counter */

uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
uint32_t FND_SEL[4] = {0x0100, 0x0200, 0x0400, 0x0800};

uint32_t j = 0; /* FND select pin index */

uint32_t num0,num1,num2,num3;  /* num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000' */

uint32_t Dtime = 0; /* Delay Time Setting Variable */


void PORT_init(void)
{
   /*
   * ===============PORT-E KEYPAD===================
   */

   PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT E */

   PTE->PDDR |= 1<<12|1<<14|1<<15;  /* Port E12,E14-E15:  Data Direction = output */
   PTE->PDDR &= ~(1<<0);  /* Port E0: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<1);  /* Port E1: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<2);  /* Port E2: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<3);  /* Port E3: Data Direction= input (default) */

   PORTE->PCR[0] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E0: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[1] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E1: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[2] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E2: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[3] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E3: MUX = GPIO, input filter enabled, internal pull-down enabled */

   PORTE->PCR[12]  = PORT_PCR_MUX(1);  /* Port E12: MUX = GPIO  */
   PORTE->PCR[14]  = PORT_PCR_MUX(1);  /* Port E14: MUX = GPIO  */
   PORTE->PCR[15]  = PORT_PCR_MUX(1);  /* Port E15: MUX = GPIO  */

   /*
   * ===============PORT-D FND=====================
   */

   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */

   PTD->PDDR |= (1<<1);   /* Port D1: Data Direction = output */
   PTD->PDDR |= (1<<2);   /* Port D2: Data Direction = output */
   PTD->PDDR |= (1<<3);   /* Port D3: Data Direction = output */
   PTD->PDDR |= (1<<4);   /* Port D4: Data Direction = output */
   PTD->PDDR |= (1<<5);   /* Port D5: Data Direction = output */
   PTD->PDDR |= (1<<6);   /* Port D6: Data Direction = output */
   PTD->PDDR |= (1<<7);   /* Port D7: Data Direction = output */

   PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
   PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
   PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
   PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
   PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
   PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
   PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

   PTD->PDDR |= 1<<8|1<<9|1<<10|1<<11;  /* Data Direction = output */
	 
   PORTD->PCR[8] = PORT_PCR_MUX(1);  /* Port D8: MUX = GPIO */
   PORTD->PCR[9] = PORT_PCR_MUX(1);  /* Port D9: MUX = GPIO */
   PORTD->PCR[10] = PORT_PCR_MUX(1);  /* Port D10: MUX = GPIO */
   PORTD->PCR[11] = PORT_PCR_MUX(1);  /* Port D11: MUX = GPIO */
}

void WDOG_disable(void)
{
   WDOG->CNT = 0xD928C520;  /* Unlock watchdog */
   WDOG->TOVAL = 0x0000FFFF;  /* Maximum timeout value */
   WDOG->CS = 0x00002100;  /* Disable watchdog */
}

void LPIT0_init(uint32_t delay)
{
   uint32_t timeout;
   /*
    * LPIT Clocking:
    */
   PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
   PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

   /*
    * LPIT Initialization:
    */
   LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

   timeout = delay*40;  /* ms setting*40000 us setting *40 */
   LPIT0->TMR[0].TVAL = timeout;  /* Chan 0 Timeout period: 40M clocks */
   LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_us(uint32_t us)
{
   LPIT0_init(us);  /* Initialize PIT0 for 1 second timeout  */
   while((LPIT0->MSR & 0x01 /*LPIT_MSR_TIF0_MASK*/) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= 0x00;  // LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}


void Seg_out(uint32_t number)
{
   Dtime = 1000;

   num3 = (number/1000)%10;
   num2 = (number/100)%10;
   num1 = (number/10)%10;
   num0 = number%10;

   // 1000
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num3];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 100
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num2];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 10
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num1];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 1
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num0];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j=0;
}

uint32_t KeyScan(void)
{
   uint32_t Kbuff = 0;
 
   Dtime = 1000;
 
   PTE->PSOR |= 1<<12;
   delay_us(Dtime);
   if(PTE->PDIR &(1<<0)) Kbuff=1;  //1
   if(PTE->PDIR &(1<<1)) Kbuff=4;  //4
   if(PTE->PDIR &(1<<2)) Kbuff=7;  //7
   if(PTE->PDIR &(1<<3)) Kbuff=11;  //*
   PTE->PCOR |= 1<<12;

   PTE->PSOR |= 1<<14;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=2;  //2
   if(PTE->PDIR & (1<<1)) Kbuff=5;  //5
   if(PTE->PDIR & (1<<2)) Kbuff=8;  //8
   if(PTE->PDIR & (1<<3)) Kbuff=0;  //0
   PTE->PCOR |= 1<<14;

   PTE->PSOR |= 1<<15;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=3;  //3
   if(PTE->PDIR & (1<<1)) Kbuff=6;  //6
   if(PTE->PDIR & (1<<2)) Kbuff=9;  //9
   if(PTE->PDIR & (1<<3)) Kbuff=12;  //#
   PTE->PCOR |= 1<<15;

   return Kbuff;
}

int main(void)
{
   WDOG_disable();  /* Disable Watchdog in case it is not done in startup code */
   PORT_init();  /* Configure ports */
   SOSC_init_8MHz();  /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();  /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   uint32_t key = 0;

   while(1)
   {
      key = KeyScan();
      Seg_out(key);
   }
}
```

### ex5-3.c

> 키패드 입력 순서대로 최대 4자리 세그먼트 출력  
> 원본: `week7 - 키패드 실습\week7\ex5-3\ex5-3.c`

```c

/*
실습문제 5-3
Keypad 입력한 숫자 순서대로 7-segment 출력
➢ 0~9 버튼 입력한 순서대로 7-segment에 최대 4자리 출
*/
#include "device_registers.h"
#include "clocks_and_modes.h"

uint32_t lpit0_ch0_flag_counter = 0;  /* LPIT0 timeout counter */

uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
uint32_t FND_SEL[4] = {0x0100, 0x0200, 0x0400, 0x0800};

uint32_t j = 0; /* FND select pin index */

uint32_t num0,num1,num2,num3;  /* num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000' */

uint32_t Dtime = 0; /* Delay Time Setting Variable */


void PORT_init(void)
{
   /*
   * ===============PORT-E KEYPAD===================
   */

   PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT E */

   PTE->PDDR |= 1<<12|1<<14|1<<15;  /* Port E12,E14-E15:  Data Direction = output */
   PTE->PDDR &= ~(1<<0);  /* Port E0: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<1);  /* Port E1: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<2);  /* Port E2: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<3);  /* Port E3: Data Direction= input (default) */

   PORTE->PCR[0] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E0: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[1] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E1: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[2] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E2: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[3] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E3: MUX = GPIO, input filter enabled, internal pull-down enabled */

   PORTE->PCR[12]  = PORT_PCR_MUX(1);  /* Port E12: MUX = GPIO  */
   PORTE->PCR[14]  = PORT_PCR_MUX(1);  /* Port E14: MUX = GPIO  */
   PORTE->PCR[15]  = PORT_PCR_MUX(1);  /* Port E15: MUX = GPIO  */

   /*
   * ===============PORT-D FND=====================
   */

   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */

   PTD->PDDR |= (1<<1);   /* Port D1: Data Direction = output */
   PTD->PDDR |= (1<<2);   /* Port D2: Data Direction = output */
   PTD->PDDR |= (1<<3);   /* Port D3: Data Direction = output */
   PTD->PDDR |= (1<<4);   /* Port D4: Data Direction = output */
   PTD->PDDR |= (1<<5);   /* Port D5: Data Direction = output */
   PTD->PDDR |= (1<<6);   /* Port D6: Data Direction = output */
   PTD->PDDR |= (1<<7);   /* Port D7: Data Direction = output */

   PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
   PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
   PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
   PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
   PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
   PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
   PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

   PTD->PDDR |= 1<<8|1<<9|1<<10|1<<11;  /* Data Direction = output */
	 
   PORTD->PCR[8] = PORT_PCR_MUX(1);  /* Port D8: MUX = GPIO */
   PORTD->PCR[9] = PORT_PCR_MUX(1);  /* Port D9: MUX = GPIO */
   PORTD->PCR[10] = PORT_PCR_MUX(1);  /* Port D10: MUX = GPIO */
   PORTD->PCR[11] = PORT_PCR_MUX(1);  /* Port D11: MUX = GPIO */
}

void WDOG_disable(void)
{
   WDOG->CNT = 0xD928C520;  /* Unlock watchdog */
   WDOG->TOVAL = 0x0000FFFF;  /* Maximum timeout value */
   WDOG->CS = 0x00002100;  /* Disable watchdog */
}

void LPIT0_init(uint32_t delay)
{
   uint32_t timeout;
   /*
    * LPIT Clocking:
    */
   PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
   PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

   /*
    * LPIT Initialization:
    */
   LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

   timeout = delay*40;  /* ms setting*40000 us setting *40 */
   LPIT0->TMR[0].TVAL = timeout;  /* Chan 0 Timeout period: 40M clocks */
   LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_us(uint32_t us)
{
   LPIT0_init(us);  /* Initialize PIT0 for 1 second timeout  */
   while((LPIT0->MSR & 0x01 /*LPIT_MSR_TIF0_MASK*/) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= 0x00;  // LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}


void Seg_out(uint32_t number)
{
   Dtime = 1000;

   num3 = (number/1000)%10;
   num2 = (number/100)%10;
   num1 = (number/10)%10;
   num0 = number%10;

   // 1000
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num3];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 100
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num2];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 10
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num1];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 1
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num0];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j=0;
}

   
uint32_t KeyScan(void)
{ 
   uint32_t Kbuff = 555;//uint32_t KeyScan(void) 함수에 사용되는 전역변수
    
   Dtime = 1000;
 
   PTE->PSOR |= 1<<12;
   delay_us(Dtime);
   if(PTE->PDIR &(1<<0)) Kbuff=1;  //1
   if(PTE->PDIR &(1<<1)) Kbuff=4;  //4
   if(PTE->PDIR &(1<<2)) Kbuff=7;  //7
   if(PTE->PDIR &(1<<3)) Kbuff=11;  //*
   PTE->PCOR |= 1<<12;

   PTE->PSOR |= 1<<14;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=2;  //2
   if(PTE->PDIR & (1<<1)) Kbuff=5;  //5
   if(PTE->PDIR & (1<<2)) Kbuff=8;  //8
   if(PTE->PDIR & (1<<3)) Kbuff=0;  //0
   PTE->PCOR |= 1<<14;

   PTE->PSOR |= 1<<15;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=3;  //3
   if(PTE->PDIR & (1<<1)) Kbuff=6;  //6
   if(PTE->PDIR & (1<<2)) Kbuff=9;  //9
   if(PTE->PDIR & (1<<3)) Kbuff=12;  //#
   PTE->PCOR |= 1<<15;

   return Kbuff;
}

int main(void)
{
   WDOG_disable();  /* Disable Watchdog in case it is not done in startup code */
   PORT_init();  /* Configure ports */
   SOSC_init_8MHz();  /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();  /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   int key = 0; //지금 눌려진 키페드
   int past_key = 0;
   int desplay_num = 0; //디스플레이 오타남
   while(1)
   {  
     key = KeyScan();

     if ((key < 10) && (key != past_key))       { // KeyScan()이 바뀌었어.
       desplay_num = (desplay_num*10 +  key)%10000;
       
     }
     past_key = key;
     Seg_out(desplay_num);
   }
}
```

### ex5-4.c

> ex5-3 + 4444 입력 시 부저 울림 (개인 추가 과제)  
> 원본: `week7 - 키패드 실습\week7\ex5-4\ex5-4.c`

```c
/*
실습문제 5-4 (개인적인 추가 과제)
Keypad 입력한 숫자 순서대로 7-segment 출력
➢ 0~9 버튼 입력한 순서대로 7-segment에 최대 4자리 출
-> 4444가 눌려지면 스피커 울림 까지 추가
*/
#include "device_registers.h"
#include "clocks_and_modes.h"

uint32_t lpit0_ch0_flag_counter = 0;  /* LPIT0 timeout counter */

uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
uint32_t FND_SEL[4] = {0x0100, 0x0200, 0x0400, 0x0800};

uint32_t j = 0; /* FND select pin index */

uint32_t num0,num1,num2,num3;  /* num is Counting value, num0 is '1', num2 is '10', num2 is '100', num3 is '1000' */

uint32_t Dtime = 0; /* Delay Time Setting Variable */


void PORT_init(void)
{
   /*
   * ===============PORT-E KEYPAD===================
   */

   PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT E */

   PTE->PDDR |= 1<<12|1<<14|1<<15;  /* Port E12,E14-E15:  Data Direction = output */
   PTE->PDDR &= ~(1<<0);  /* Port E0: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<1);  /* Port E1: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<2);  /* Port E2: Data Direction= input (default) */
   PTE->PDDR &= ~(1<<3);  /* Port E3: Data Direction= input (default) */

   PORTE->PCR[0] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E0: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[1] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E1: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[2] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E2: MUX = GPIO, input filter enabled, internal pull-down enabled */
   PORTE->PCR[3] = PORT_PCR_MUX(1)|PORT_PCR_PFE(1)|PORT_PCR_PE(1)|PORT_PCR_PS(0);  /* Port E3: MUX = GPIO, input filter enabled, internal pull-down enabled */

   PORTE->PCR[12]  = PORT_PCR_MUX(1);  /* Port E12: MUX = GPIO  */
   PORTE->PCR[14]  = PORT_PCR_MUX(1);  /* Port E14: MUX = GPIO  */
   PORTE->PCR[15]  = PORT_PCR_MUX(1);  /* Port E15: MUX = GPIO  */

   /*
   * ===============PORT-D FND, 피에조 부저=====================
   */

   PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; /* Enable clock for PORT D */

   PTD->PDDR |= (1<<1);   /* Port D1: Data Direction = output */
   PTD->PDDR |= (1<<2);   /* Port D2: Data Direction = output */
   PTD->PDDR |= (1<<3);   /* Port D3: Data Direction = output */
   PTD->PDDR |= (1<<4);   /* Port D4: Data Direction = output */
   PTD->PDDR |= (1<<5);   /* Port D5: Data Direction = output */
   PTD->PDDR |= (1<<6);   /* Port D6: Data Direction = output */
   PTD->PDDR |= (1<<7);   /* Port D7: Data Direction = output */

   PORTD->PCR[1] = PORT_PCR_MUX(1); /* Port D1: MUX = GPIO */
   PORTD->PCR[2] = PORT_PCR_MUX(1); /* Port D2: MUX = GPIO */
   PORTD->PCR[3] = PORT_PCR_MUX(1); /* Port D3: MUX = GPIO */
   PORTD->PCR[4] = PORT_PCR_MUX(1); /* Port D4: MUX = GPIO */
   PORTD->PCR[5] = PORT_PCR_MUX(1); /* Port D5: MUX = GPIO */
   PORTD->PCR[6] = PORT_PCR_MUX(1); /* Port D6: MUX = GPIO */
   PORTD->PCR[7] = PORT_PCR_MUX(1); /* Port D7: MUX = GPIO */

   PTD->PDDR |= 1<<8|1<<9|1<<10|1<<11;  /* Data Direction = output */
	 
   PORTD->PCR[8] = PORT_PCR_MUX(1);  /* Port D8: MUX = GPIO */
   PORTD->PCR[9] = PORT_PCR_MUX(1);  /* Port D9: MUX = GPIO */
   PORTD->PCR[10] = PORT_PCR_MUX(1);  /* Port D10: MUX = GPIO */
   PORTD->PCR[11] = PORT_PCR_MUX(1);  /* Port D11: MUX = GPIO */
   
   //피에조 부저
   PTD->PDDR |= 1<<12; /* Data Direction = output */
   PORTD->PCR[12] = PORT_PCR_MUX(1);  /* Port D12: MUX = GPIO */
   PTD->PCOR |= 1<<12; /* 부저 off */

   
  
}

void WDOG_disable(void)
{
   WDOG->CNT = 0xD928C520;  /* Unlock watchdog */
   WDOG->TOVAL = 0x0000FFFF;  /* Maximum timeout value */
   WDOG->CS = 0x00002100;  /* Disable watchdog */
}

void LPIT0_init(uint32_t delay)
{
   uint32_t timeout;
   /*
    * LPIT Clocking:
    */
   PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* Clock Src = 6 (SPLL2_DIV2_CLK)*/
   PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* Enable clk to LPIT0 regs       */

   /*
    * LPIT Initialization:
    */
   LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: Timer chans stop in Debug mode */
                                        /* DOZE_EN=0: Timer chans are stopped in DOZE mode */
                                        /* SW_RST=0: SW reset does not reset timer chans, regs */
                                        /* M_CEN=1: enable module clk (allows writing other LPIT0 regs) */

   timeout = delay*40;  /* ms setting*40000 us setting *40 */
   LPIT0->TMR[0].TVAL = timeout;  /* Chan 0 Timeout period: 40M clocks */
   LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
                              /* T_EN=1: Timer channel is enabled */
                              /* CHAIN=0: channel chaining is disabled */
                              /* MODE=0: 32 periodic counter mode */
                              /* TSOT=0: Timer decrements immediately based on restart */
                              /* TSOI=0: Timer does not stop after timeout */
                              /* TROT=0 Timer will not reload on trigger */
                              /* TRG_SRC=0: External trigger soruce */
                              /* TRG_SEL=0: Timer chan 0 trigger source is selected*/
}

void delay_us(uint32_t us)
{
   LPIT0_init(us);  /* Initialize PIT0 for 1 second timeout  */
   while((LPIT0->MSR & 0x01 /*LPIT_MSR_TIF0_MASK*/) == 0);  /* Wait for LPIT0 CH0 Flag */
   lpit0_ch0_flag_counter++;  /* Increment LPIT0 timeout counter */
   LPIT0->MSR |= 0x00;  // LPIT_MSR_TIF0_MASK; /* Clear LPIT0 timer flag 0 */
}


void Seg_out(uint32_t number)
{
   Dtime = 1000;

   num3 = (number/1000)%10;
   num2 = (number/100)%10;
   num1 = (number/10)%10;
   num0 = number%10;

   // 1000
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num3];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 100
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num2];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 10
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num1];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j++;

   // 1
   PTD->PSOR = FND_SEL[j];
   PTD->PCOR =0x7f;
   PTD->PSOR = FND_DATA[num0];
   delay_us(Dtime);
   PTD->PCOR = 0xfff;
   j=0;
}

   
uint32_t KeyScan(void)
{ 
   uint32_t Kbuff = 555;//uint32_t KeyScan(void) 함수에 사용되는 전역변수
    
   Dtime = 1000;
 
   PTE->PSOR |= 1<<12;
   delay_us(Dtime);
   if(PTE->PDIR &(1<<0)) Kbuff=1;  //1
   if(PTE->PDIR &(1<<1)) Kbuff=4;  //4
   if(PTE->PDIR &(1<<2)) Kbuff=7;  //7
   if(PTE->PDIR &(1<<3)) Kbuff=11;  //*
   PTE->PCOR |= 1<<12;

   PTE->PSOR |= 1<<14;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=2;  //2
   if(PTE->PDIR & (1<<1)) Kbuff=5;  //5
   if(PTE->PDIR & (1<<2)) Kbuff=8;  //8
   if(PTE->PDIR & (1<<3)) Kbuff=0;  //0
   PTE->PCOR |= 1<<14;

   PTE->PSOR |= 1<<15;
   delay_us(Dtime);
   if(PTE->PDIR & (1<<0)) Kbuff=3;  //3
   if(PTE->PDIR & (1<<1)) Kbuff=6;  //6
   if(PTE->PDIR & (1<<2)) Kbuff=9;  //9
   if(PTE->PDIR & (1<<3)) Kbuff=12;  //#
   PTE->PCOR |= 1<<15;

   return Kbuff;
}
int do_malrodi(void)
{   //도어락이 열렸어 1이 출력되면 멜로디 출력이 끝난거임
    PTD->PSOR |= 1<<12;  /* Buzzor on */ 
    delay_us(1000); //1ms
    PTD->PCOR |= 1<<12;  /* Buzzor off */ 
    delay_us(1000000); //0.1s
    PTD->PSOR |= 1<<12;  /* Buzzor on */ 
    delay_us(1000); //1ms
    PTD->PCOR |= 1<<12;  /* Buzzor off */ 
    delay_us(1000000); //0.1s
    
    return 1;
}
int main(void)
{
   WDOG_disable();  /* Disable Watchdog in case it is not done in startup code */
   PORT_init();  /* Configure ports */
   SOSC_init_8MHz();  /* Initialize system oscilator for 8 MHz xtal */
   SPLL_init_160MHz();  /* Initialize SPLL to 160 MHz with 8 MHz SOSC */
   NormalRUNmode_80MHz();  /* Init clocks: 80 MHz sysclk & core, 40 MHz bus, 20 MHz flash */

   int key = 0; //지금 눌려진 키페드
   int past_key = 0;
   int desplay_num = 0; //디스플레이 오타남
    while(1)
     {  
       key = KeyScan();
       if ((key < 10) && (key != past_key))       { // KeyScan()이 바뀌었어.
         desplay_num = (desplay_num*10 +  key)%10000;
       }
       past_key = key;
       Seg_out(desplay_num);
       if (desplay_num == 4444) {
         if (do_malrodi() == 1) {
           }
     }
  }
 }
```

---
