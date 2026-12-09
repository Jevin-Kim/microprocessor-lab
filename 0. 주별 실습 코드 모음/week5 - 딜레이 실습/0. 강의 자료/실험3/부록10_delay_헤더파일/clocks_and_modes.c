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

#include "device_registers.h"	/* S32K144 주변장치 선언 포함 */
#include "clocks_and_modes.h"

void SOSC_init_8MHz(void)
{
	/*!
	 * SOSC 초기화 (8 MHz):
	 * ===================================================
	 */
	SCG->SOSCDIV = SCG_SOSCDIV_SOSCDIV1(1)|
				   SCG_SOSCDIV_SOSCDIV2(1);  	/* SOSCDIV1 & SOSCDIV2 = 1: 1로 분주 */
	SCG->SOSCCFG  =	SCG_SOSCCFG_RANGE(2)|		/* Range=2: 중간 주파수 (SOSC 1MHz-8MHz 사이) */
					SCG_SOSCCFG_EREFS_MASK;		/* HGO=0: 크리스탈 발진기를 저전력 모드로 설정 */
  	  	  	  	  	  	  	  	  	  	  	  	/* EREFS=1: 입력이 외부 크리스탈 */

  while(SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK); 	/* SOSCCSR이 언락되었는지 확인 */
  SCG->SOSCCSR = SCG_SOSCCSR_SOSCEN_MASK; 		/* LK=0: SOSCCSR을 쓸 수 있음 */
												/* SOSCCMRE=0: OSC CLK 모니터 IRQ(활성화 시) */
												/* SOSCCM=0: OSC CLK 모니터 비활성화 */
												/* SOSCERCLKEN=0: 시스템 OSC 3V ERCLK 출력 클록 비활성화 */
												/* SOSCLPEN=0: 시스템 OSC가 VLP 모드에서 비활성화 */
												/* SOSCSTEN=0: 시스템 OSC가 Stop 모드에서 비활성화 */
												/* SOSCEN=1: 발진기 활성화 */

while(!(SCG->SOSCCSR & SCG_SOSCCSR_SOSCVLD_MASK));	/* 시스템 OSC 클록이 유효해질 때까지 대기 */
}

void SPLL_init_160MHz(void)
{
	/*!
	 * SPLL 초기화 (160 MHz):
	 * ===================================================
	 */
  while(SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK); 	/* SPLLCSR이 언락되었는지 확인 */
  SCG->SPLLCSR &= ~SCG_SPLLCSR_SPLLEN_MASK;  	/* SPLLEN=0: SPLL은 비활성화됨 (기본값) */

  SCG->SPLLDIV |= 	SCG_SPLLDIV_SPLLDIV1(2)|	/* SPLLDIV1 2로 분주 */
					SCG_SPLLDIV_SPLLDIV2(3);  	/* SPLLDIV2 4로 분주 */

  SCG->SPLLCFG = SCG_SPLLCFG_MULT(24);			/* PREDIV=0: SOSC_CLK을 0+1=1로 분주 */
  	  	  	  	  	  	  	  	  	  	  		/* MULT=24: 시스템 PLL을 4+24=40으로 곱셈 */
										  		/* SPLL_CLK = 8MHz / 1 * 40 / 2 = 160 MHz */

  while(SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK); 	/* SPLLCSR이 언락되었는지 확인 */
  SCG->SPLLCSR |= SCG_SPLLCSR_SPLLEN_MASK; 		/* LK=0: SPLLCSR을 쓸 수 있음 */
                             	 	 	 		/* SPLLCMRE=0: SPLL CLK 모니터 IRQ(활성화 시) */
                             	 	 	 	 	/* SPLLCM=0: SPLL CLK 모니터 비활성화 */
                             	 	 	 	 	/* SPLLSTEN=0: SPLL이 Stop 모드에서 비활성화 */
                             	 	 	 	 	/* SPLLEN=1: SPLL 활성화 */

  while(!(SCG->SPLLCSR & SCG_SPLLCSR_SPLLVLD_MASK)); /* SPLL이 유효해질 때까지 대기 */
}

void NormalRUNmode_80MHz (void)
{
/*! Slow IRC는 리셋 시에 고주파 범위(8 MHz)로 활성화된다.
 *	SIRCDIV2_CLK와 SIRCDIV1_CLK를 활성화, 1로 분주 = 8MHz
 *  비동기 클록 소스.
 * ==========================================
*/
	SCG->SIRCDIV = SCG_SIRCDIV_SIRCDIV1(1)
				 | SCG_SIRCDIV_SIRCDIV2(1);

/*!
 *  일반 RUN 모드로 변경: 8MHz SOSC, 80 MHz PLL:
 *  ====================================================
 */
  SCG->RCCR=SCG_RCCR_SCS(6)      /* PLL을 클록 소스로 선택 */
    |SCG_RCCR_DIVCORE(0b01)      /* DIVCORE=1, 2로 분주: 코어 클록 = 160/2 MHz = 80 MHz */
    |SCG_RCCR_DIVBUS(0b01)       /* DIVBUS=1, 2로 분주: 버스 클록 = 40 MHz */
    |SCG_RCCR_DIVSLOW(0b10);     /* DIVSLOW=2, 2로 분주: SCG slow, 플래시 클록 = 26 2/3 MHz */

  while (((SCG->CSR & SCG_CSR_SCS_MASK) >> SCG_CSR_SCS_SHIFT ) != 6) {}	/* 시스템 클록 소스 = SPLL이 될 때까지 대기 */
}

