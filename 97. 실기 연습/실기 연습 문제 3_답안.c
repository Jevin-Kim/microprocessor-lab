/*
## 문제 3: 7-세그먼트 2자리 표시 (15점)

### 문제 설명
7-세그먼트 FND(Feature Numeric Display)에 **99**를 표시하는 프로그램을 작성하라.

### 핀 할당
- **세그먼트 선 (A~G)**: PTD1~D7 (공통 캐소드, Active-high)
- **자릿수 선택**: PTD10(십의자리 com), PTD11(일의자리 com)

### 핵심 함수
1. `num(digit)`: 1자리 숫자를 세그먼트 패턴으로 변환
2. `Seg_out_2digit(number)`: 2자리 수를 멀티플렉싱으로 표시 (10회 반복)

### 필수 전역변수
- `lpit0_ch0_flag_counter`: LPIT0 타이머 카운터
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

/* ===== 전역변수 ===== */
int lpit0_ch0_flag_counter = 0;  // LPIT0 타이머 카운터 (delay_ms/delay_us 필수)


/* ========== LPIT0 타이머 초기화 ========== */

void LPIT0_init(uint32_t delay_ms) {
    uint32_t timeout;

    // LPIT 클럭 설정
    PCC->PCCn[PCC_LPIT_INDEX]  = PCC_PCCn_PCS(6);      // Clock Src = 6 (SPLL2_DIV2_CLK)
    PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;    // LPIT0에 클럭 공급

    // LPIT 초기화
    LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;    // M_CEN=1: 모듈 클럭 활성화

    timeout = delay_ms * 40000;           // 40MHz 클럭 → 1ms = 40000클럭
    LPIT0->TMR[0].TVAL   = timeout;
    LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;  // T_EN=1: 타이머 활성화
}

void delay_ms(volatile int ms) {
    LPIT0_init(ms);
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}  // 플래그 대기 (루프 본문 비어있음)
    lpit0_ch0_flag_counter++;                          // 루프 밖에서 카운터 증가
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;                  // 플래그 클리어
}


/* ========== 포트 초기화 ========== */

void PORT_init(void) {
    // PORT D 클럭 인에이블
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1~D7: 세그먼트 선 (출력, Active-high)
    for (int n = 1; n <= 7; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX = 1: GPIO 모드
        PTD->PDDR |= (1 << n);            // 출력 방향
    }

    // PTD10~D11: 자릿수 선택 (출력, Active-low)
    // PTD10: 십의자리 선택 (D10=0이면 십의자리 활성)
    // PTD11: 일의자리 선택 (D11=0이면 일의자리 활성)
    for (int n = 10; n <= 11; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX = 1: GPIO 모드
        PTD->PDDR |= (1 << n);            // 출력 방향
    }

    // 초기화: 모든 세그먼트와 자릿수 선택을 OFF (1)
    PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7) | (1<<10) | (1<<11);
}


/* ========== 세그먼트 제어 함수 ========== */

void num(int digit) {
    /*
    1자리 숫자(0~9)를 세그먼트 패턴으로 변환하여 PTD1~D7에 출력
    
    7-세그먼트 레이아웃:
           A (PTD1)
          ----
      F   ㅣ   ㅣ B (PTD2)
    (PTD6)ㅣ G ㅣ
          ----   (PTD7)
      E   ㅣ   ㅣ C (PTD3)
    (PTD5)ㅣ   ㅣ
          ----
           D (PTD4)
    
    각 숫자별 켜는 세그먼트:
    0: A,B,C,D,E,F (모두 제외 G)
    1: B,C
    2: A,B,D,E,G
    3: A,B,C,D,G
    4: B,C,F,G
    5: A,C,D,F,G
    6: A,C,D,E,F,G
    7: A,B,C
    8: A,B,C,D,E,F,G (모두)
    9: A,B,C,D,F,G
    */

    // 먼저 모든 세그먼트 끄기
    PTD->PCOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7);

    // 각 숫자에 해당하는 세그먼트 켜기 (PSOR 사용)
    switch (digit) {
        case 0:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6);  // A,B,C,D,E,F
            break;
        case 1:
            PTD->PSOR |= (1<<2) | (1<<3);  // B,C
            break;
        case 2:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<4) | (1<<5) | (1<<7);  // A,B,D,E,G
            break;
        case 3:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<7);  // A,B,C,D,G
            break;
        case 4:
            PTD->PSOR |= (1<<2) | (1<<3) | (1<<6) | (1<<7);  // B,C,F,G
            break;
        case 5:
            PTD->PSOR |= (1<<1) | (1<<3) | (1<<4) | (1<<6) | (1<<7);  // A,C,D,F,G
            break;
        case 6:
            PTD->PSOR |= (1<<1) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7);  // A,C,D,E,F,G
            break;
        case 7:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<3);  // A,B,C
            break;
        case 8:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7);  // 모두
            break;
        case 9:
            PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<6) | (1<<7);  // A,B,C,D,F,G
            break;
    }
}

void Seg_out_2digit(int number) {
    /*
    2자리 숫자를 멀티플렉싱으로 표시
    
    동작:
    1. 십의자리와 일의자리를 각각 2ms씩 번갈아 출력
    2. 이를 10회 반복하면 인간의 눈에 동시에 보임 (잔상 효과)
    
    자릿수 선택 (Active-low):
    - PTD10=0: 십의자리 활성
    - PTD11=0: 일의자리 활성
    */

    int d10 = number / 10;  // 십의자리 (9)
    int d1  = number % 10;  // 일의자리 (9)

    // 10회 반복 (멀티플렉싱)
    for (int j = 0; j < 10; j++) {
        // 십의자리 표시
        num(d10);                   // 십의자리 숫자를 세그먼트에 표시
        PTD->PSOR |= (1<<11);       // D11=1: 일의자리 비활성
        PTD->PCOR |= (1<<10);       // D10=0: 십의자리 활성
        delay_ms(2);                // 2ms 표시

        // 일의자리 표시
        num(d1);                    // 일의자리 숫자를 세그먼트에 표시
        PTD->PCOR |= (1<<11);       // D11=0: 일의자리 활성
        PTD->PSOR |= (1<<10);       // D10=1: 십의자리 비활성
        delay_ms(2);                // 2ms 표시
    }
}


/* ========== 메인 함수 ========== */

int main(void) {
    // 시스템 초기화
    WDOG_disable();        // 워치독 비활성화 (필수!)
    SOSC_init_8MHz();      // 외부 오실레이터 8MHz
    SPLL_init_160MHz();    // SPLL 160MHz (8MHz SOSC 기반)
    NormalRUNmode_80MHz(); // sysclk/core 80MHz, bus 40MHz, flash 20MHz

    // 포트 초기화
    PORT_init();

    // 99 표시
    Seg_out_2digit(99);

    // 무한 루프 (여기서는 한 번 표시 후 대기)
    while (1) {
        // 필요시 계속 표시하려면:
        // Seg_out_2digit(99);
    }

    return 0;
}
