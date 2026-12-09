/*
 * 초기화 함수 통합 모듈
 * 
 * 모든 모드에서 사용하는 공통 초기화 함수들을 한 곳에 정리
 * - 시스템 기본 초기화 (WDOG, 클록, 모드)
 * - 포트 및 핀 설정
 * - PWM (FTM0) 초기화
 * - ADC 초기화
 * - 타이머 (LPIT0) 초기화
 * - 인터럽트 (NVIC) 설정
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"
#include "common.h"

/* ==================== 시스템 기본 초기화 ==================== */

void WDOG_disable(void)
{
    /* 시스템 기본 초기화 1: 워치독 타이머 비활성화 */
    WDOG->CNT = 0xD928C520;      /* 워치독 잠금 해제 */
    WDOG->TOVAL = 0x0000FFFF;    /* 최대 타임아웃 값 설정 */
    WDOG->CS = 0x00002100;       /* 워치독 비활성화 */
}

/* 시스템 기본 초기화 2, 3, 4는 clocks_and_modes.h에 정의됨
 * - SOSC_init_8MHz()      : 8MHz 외부 발진기 초기화
 * - SPLL_init_160MHz()    : 160MHz PLL 초기화
 * - NormalRUNmode_80MHz() : 80MHz 동작 모드 설정
 */

/* ==================== 포트 및 핀 설정 ==================== */

void PORT_init(void)
{
    /* 포트 핀 초기화 및 멀티플렉싱 설정 */
    
    /* PORTD 클록 활성화 */
    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PTD16: LED 출력 (FTM0_CH1 PWM) */
    PORTD->PCR[PTD_LED] |= PORT_PCR_MUX(2);
    
    /* PTC15: CdS 조도센서 입력 (ADC0_SE13, 함수 내에서 자동 설정) */
    /* PTC14: 가변저항 입력 (ADC0_SE12, 함수 내에서 자동 설정) */
    
    /* PTB13 또는 PTB14: 푸시 버튼 입력 (인터럽트 처리용, 필요시 추가) */
    /* 주의: 현재는 mode_select 변수로 버튼 상태 모의 */
}

/* ==================== PWM (FTM0) 초기화 ==================== */

void FTM_init(void)
{
    /* FTM0 클록 설정 */
    PCC->PCCn[PCC_FTM0_INDEX] &= ~PCC_PCCn_CGC_MASK;    /* 설정을 위해 클록 비활성화 */
    PCC->PCCn[PCC_FTM0_INDEX] |= PCC_PCCn_PCS(0b010)    /* 클록 소스 = 8MHz SIRCDIV1_CLK */
                                | PCC_PCCn_CGC_MASK;    /* FTM 레지스터 클록 활성화 */
    
    /* FTM0 카운터 모드 설정 */
    FTM0->SC = FTM_SC_PWMEN1_MASK      /* CH1 PWM 출력 활성화 */
             | FTM_SC_PS(0);           /* 프리스케일러 = 1 */
    
    /* FTM0 카운터 범위 설정 (PWM 주기) */
    FTM0->MOD = 8000 - 1;              /* 카운터 최대값 = 7999
                                           주기 = 8000 클록 / 8MHz = 1ms */
    FTM0->CNTIN = FTM_CNTIN_INIT(0);   /* 카운터 초기값 = 0 */
    
    /* FTM0 CH1 PWM 모드 설정 */
    FTM0->CONTROLS[1].CnSC |= FTM_CnSC_MSB_MASK;   /* 모드 선택 비트 설정 */
    FTM0->CONTROLS[1].CnSC |= FTM_CnSC_ELSA_MASK;  /* 엣지 정렬 PWM, LOW 활성화 */
    
    /* 주의: FTM0_CH1_PWM()에서 FTM0->SC |= FTM_SC_CLKS(3)로 클록 시작 */
}

/* ==================== ADC 초기화 ==================== */

void ADC_init_channels(void)
{
    /* ADC 초기화는 ADC.h의 ADC_init() 함수 사용
     * 추가 채널 설정이 필요한 경우 여기에 작성
     * 
     * 현재 사용 채널:
     * - ADC0_SE13 (PTC15): CdS 조도센서
     * - ADC0_SE12 (PTC14): 가변저항
     */
    
    ADC_init();  /* ADC.h에 정의된 초기화 함수 호출 */
}

/* ==================== 타이머 (LPIT0) 초기화 ==================== */

void NVIC_init_IRQs(void)
{
    /* NVIC (Nested Vectored Interrupt Controller) 설정
     * LPIT0 채널 0 인터럽트 활성화 (IRQ 48) */
    
    /* 펜딩 인터럽트 플래그 클리어 */
    S32_NVIC->ICPR[1] |= 1 << (48 % 32);
    
    /* 인터럽트 활성화 */
    S32_NVIC->ISER[1] |= 1 << (48 % 32);
    
    /* 우선순위 설정 (0xA0 = 160, 범위 0-240) */
    S32_NVIC->IP[48] = 0xA0;
}

void LPIT0_init(void)
{
    /* LPIT0 클록 설정 */
    PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);      /* 클록 소스 = 6 (SPLL2_DIV2_CLK) */
    PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;   /* LPIT0 레지스터 클록 활성화 */
    
    /* LPIT0 모듈 제어 */
    LPIT0->MCR = 0x00000001;  /* M_CEN=1: 모듈 클록 활성화 (레지스터 쓰기 가능) */
    
    /* LPIT0 인터럽트 활성화 */
    LPIT0->MIER = 0x01;       /* TIE0=1: 채널 0 타이머 인터럽트 활성화 */
    
    /* LPIT0 채널 0 설정 */
    LPIT0->TMR[0].TVAL = 40000000;     /* 타임아웃 주기 = 40M 클록 = 1초
                                           (클록 소스 = 40MHz SPLL2_DIV2_CLK) */
    LPIT0->TMR[0].TCTRL = 0x00000001;  /* T_EN=1: 타이머 채널 활성화 */
}

/* ==================== 모든 초기화 함수 호출 ==================== */

void system_init(void)
{
    /* 시스템 기본 초기화 */
    WDOG_disable();             /* 워치독 비활성화 */
    SOSC_init_8MHz();           /* 8MHz 외부 발진기 초기화 */
    SPLL_init_160MHz();         /* 160MHz PLL 초기화 */
    NormalRUNmode_80MHz();      /* 80MHz 동작 모드 설정 */
    
    /* 모듈별 초기화 */
    PORT_init();                /* 포트 및 핀 설정 */
    FTM_init();                 /* PWM (FTM0) 초기화 */
    ADC_init_channels();        /* ADC 초기화 */
    NVIC_init_IRQs();           /* 인터럽트 (NVIC) 설정 */
    LPIT0_init();               /* 타이머 (LPIT0) 초기화 */
}
