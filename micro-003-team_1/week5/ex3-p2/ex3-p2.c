/*
 * 실험6 실습 문제 2: 가변저항 ADC 값을 4자리 7-segment에 숫자로 표시
 * - 가변저항(키트 J28-1) → PTC15 = ADC0_SE13
 * - 표시 값: 전압(mV) 0 ~ 5000  (예: 3.1V → "3098")
 * - FND 결선: 세그먼트 A~G → PTD1~PTD7, 자리 선택 천/백/십/일 → PTD8, PTD9, PTD10, PTD12
 * - 필요한 파일: ADC.c, ADC.h, clocks_and_modes.c, clocks_and_modes.h (부록12)
 */
#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

#define ADC_CHANNEL   13      /* 키트 가변저항 PTC15. 보드 가변저항이면 12 */
#define DIGIT_US      1000    /* 한 자리를 켜 두는 시간 (us) */
#define UPDATE_EVERY  50      /* 표시 값을 바꾸는 주기 (화면 50번 = 약 0.2초) */

/* 숫자 0~9 세그먼트 데이터: bit1=A ... bit7=G (실습예제2와 동일) */
const uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
/* 자리 선택 핀 번호: 천, 백, 십, 일
 * PTD11 출력이 안 돼서 일의 자리를 PTD12로 옮김. 다른 핀을 쓰려면 숫자만 바꾸면 됨 */
#define DIG0_PIN  8
#define DIG1_PIN  9
#define DIG2_PIN  10
#define DIG3_PIN  12
const uint32_t FND_SEL[4]  = {1u<<DIG0_PIN, 1u<<DIG1_PIN, 1u<<DIG2_PIN, 1u<<DIG3_PIN};
#define SEG_ALL  0xFEu        /* PTD1~PTD7 세그먼트 */
#define SEL_ALL  ((1u<<DIG0_PIN)|(1u<<DIG1_PIN)|(1u<<DIG2_PIN)|(1u<<DIG3_PIN))
#define FND_ALL  (SEG_ALL | SEL_ALL)   /* FND에 쓰는 핀 전체 */

void WDOG_disable(void)
{
    WDOG->CNT   = 0xD928C520;
    WDOG->TOVAL = 0x0000FFFF;
    WDOG->CS    = 0x00002100;
}

/* ---------- 타이머: LPIT0 채널 0으로 us 단위 지연 ---------- */
void LPIT0_init(void)
{
    PCC->PCCn[PCC_LPIT_INDEX]  = PCC_PCCn_PCS(6);      /* 클럭 소스: SPLL2_DIV2 = 40 MHz */
    PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;    /* 클럭 켜기 */
    LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;                 /* LPIT 모듈 켜기 */
}

void delay_us(uint32_t us)
{
    LPIT0->TMR[0].TCTRL = 0;                    /* 채널 정지 */
    LPIT0->TMR[0].TVAL  = us * 40;              /* 40 MHz → 1 us = 40 카운트 */
    LPIT0->MSR = LPIT_MSR_TIF0_MASK;            /* 이전 깃발 지우기 (1을 써야 지워짐) */
    LPIT0->TMR[0].TCTRL = LPIT_TMR_TCTRL_T_EN_MASK;   /* 시작 */
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) { } /* 다 셀 때까지 대기 */
    LPIT0->MSR = LPIT_MSR_TIF0_MASK;            /* 깃발 지우기 */
}

/* ---------- 포트: FND용 핀 출력 ---------- */
void PORT_init(void)
{
    int pin;
    PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;   /* PORTD 클럭 */
    for (pin = 1; pin <= 31; pin++) {                   /* FND에 쓰는 핀만 GPIO로 */
        if (FND_ALL & (1u << pin)) PORTD->PCR[pin] = PORT_PCR_MUX(1);
    }
    PTD->PDDR |= FND_ALL;                               /* 출력 */
    PTD->PCOR  = FND_ALL;                               /* 처음엔 모두 끔 */
    /* PTC15(ADC 입력)는 PCR을 건드리지 않음 (리셋 상태 = 아날로그 입력) */
}

/* ---------- 4자리 출력: 한 자리씩 번갈아 켜기 (다이나믹 구동) ---------- */
void Seg_out(uint32_t number)
{
    uint32_t d[4];
    int k;
    d[0] = (number / 1000) % 10;    /* 천 */
    d[1] = (number / 100)  % 10;    /* 백 */
    d[2] = (number / 10)   % 10;    /* 십 */
    d[3] =  number         % 10;    /* 일 */

    for (k = 0; k < 4; k++) {
        PTD->PCOR = FND_ALL;                        /* 이전 자리 끄기 (겹침 방지) */
        PTD->PSOR = FND_SEL[k] | FND_DATA[d[k]];    /* k번째 자리 선택 + 숫자 모양 */
        delay_us(DIGIT_US);                         /* 잠깐 켜 두기 */
    }
    PTD->PCOR = FND_ALL;
}

int main(void)
{
    uint32_t mV = 0, shown = 0;
    int count = 0;

    WDOG_disable();
    SOSC_init_8MHz();
    SPLL_init_160MHz();        /* SPLLDIV2 = 160/4 = 40 MHz → LPIT 클럭 */
    NormalRUNmode_80MHz();
    PORT_init();
    LPIT0_init();
    ADC_init();

    for (;;) {
        /* ① ~ ③ 예제1과 동일: 변환 시작 → 완료 대기 → mV 읽기 */
        convertAdcChan(ADC_CHANNEL);
        while (adc_complete() == 0) { }
        mV = read_adc_chx();

        /* ④ 표시 값은 0.2초마다만 갱신 (끝자리가 너무 빨리 떨려 읽기 힘든 것 방지) */
        if (count == 0) shown = mV;
        count++;
        if (count >= UPDATE_EVERY) count = 0;

        /* ⑤ 4자리에 표시 (4자리 × 1 ms = 4 ms) */
        Seg_out(shown);
    }
}