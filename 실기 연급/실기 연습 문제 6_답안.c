/*
## 문제 6: 통합 프로젝트 (20점)

### 문제 설명
키패드에서 입력한 숫자를 7-세그먼트에 표시하고, 특정 조건에서 부저를 울리는 통합 프로젝트를 구현하라.

### 요구사항
1. **입력**: 3×4 키패드 (1~9, 0, *, #)
2. **출력**: 
   - 4자리 7-세그먼트 (PTD1~D7: 세그먼트, PTD8~D11: 자릿수)
   - 부저 (PTD12, Active-high)
3. **동작**:
   - 숫자 키(0~9): 입력 받아서 세그먼트에 표시 (최대 4자리)
   - '*' 키: 입력 초기화
   - 4자리 모두 입력되면: 부저 울림 (200ms), 자동 초기화

### 핵심 함수
1. `KeyScan()`: 키패드 스캔
2. `num_prob6(digit)`: 1자리 숫자 → 세그먼트 패턴
3. `Seg_out_4digit(number)`: 4자리 숫자 멀티플렉싱 표시
4. `beep(ms)`: 부저 울림

### 필수 전역변수
- `lpit0_ch0_flag_counter`: LPIT0 타이머 카운터
- `key_buffer[4]`: 입력한 키 저장
- `key_count`: 현재 입력된 키 개수
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

/* ===== 전역변수 ===== */
int lpit0_ch0_flag_counter = 0;  // LPIT0 타이머 카운터 (delay_ms/delay_us 필수)
uint32_t Dtime = 0;              // 딜레이 시간 (KeyScan/Seg_out 공유)

// 세그먼트 표시용
uint32_t num0, num1, num2, num3;  // 각 자릿수 (일/십/백/천)
uint32_t j = 0;                   // Seg_out에서 자릿수 선택 순환

// 키패드 입력 버퍼
uint32_t key_buffer[4] = {0};  // 입력한 키 저장 (최대 4개)
uint32_t key_count = 0;        // 현재 입력된 키 개수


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

void delay_us(uint32_t us) {
    LPIT0_init(us);
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}
    lpit0_ch0_flag_counter++;
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
}


/* ========== 포트 초기화 ========== */

void PORT_init(void) {
    // PORT D 클럭 인에이블
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PORT E 클럭 인에이블
    PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1~D7: 세그먼트 선 (출력, Active-high)
    for (int n = 1; n <= 7; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }

    // PTD8~D11: 자릿수 선택 (출력, Active-low)
    for (int n = 8; n <= 11; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }

    // PTD12: 부저 (출력, Active-high)
    PORTD->PCR[12] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 12);
    PTD->PCOR |= (1 << 12);  // 초기: LOW (무음)

    // PTE12, PTE14, PTE15: 키패드 행 (출력)
    PORTE->PCR[12] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 12);
    PORTE->PCR[14] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 14);
    PORTE->PCR[15] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 15);

    // PTE0~3: 키패드 열 (입력, 풀다운 + 필터)
    for (int n = 0; n <= 3; n++) {
        PORTE->PCR[n] = PORT_PCR_MUX(1) | PORT_PCR_PFE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(0);
        PTD->PDDR &= ~(1 << n);  // 입력
    }

    // 초기화
    // 세그먼트 끄기
    PTD->PCOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7);
    // 자릿수 선택 OFF (1)
    PTD->PSOR |= (1<<8) | (1<<9) | (1<<10) | (1<<11);
}


/* ========== 세그먼트 제어 함수 ========== */

void num_prob6(int digit) {
    /*
    1자리 숫자를 세그먼트 패턴으로 변환
    */
    // 먼저 모든 세그먼트 끄기
    PTD->PCOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7);

    // 각 숫자에 해당하는 세그먼트 켜기
    switch (digit) {
        case 0: PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6); break;  // A,B,C,D,E,F
        case 1: PTD->PSOR |= (1<<2) | (1<<3); break;                                     // B,C
        case 2: PTD->PSOR |= (1<<1) | (1<<2) | (1<<4) | (1<<5) | (1<<7); break;          // A,B,D,E,G
        case 3: PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<7); break;          // A,B,C,D,G
        case 4: PTD->PSOR |= (1<<2) | (1<<3) | (1<<6) | (1<<7); break;                   // B,C,F,G
        case 5: PTD->PSOR |= (1<<1) | (1<<3) | (1<<4) | (1<<6) | (1<<7); break;          // A,C,D,F,G
        case 6: PTD->PSOR |= (1<<1) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7); break; // A,C,D,E,F,G
        case 7: PTD->PSOR |= (1<<1) | (1<<2) | (1<<3); break;                           // A,B,C
        case 8: PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5) | (1<<6) | (1<<7); break; // 모두
        case 9: PTD->PSOR |= (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<6) | (1<<7); break; // A,B,C,D,F,G
    }
}

void Seg_out_4digit(uint32_t number) {
    /*
    4자리 숫자를 멀티플렉싱으로 표시
    
    각 자리를 순차적으로 표시하되, 반복하면서 인간의 눈에 동시에 보이도록 함
    */
    num0 = number % 10;
    num1 = (number / 10) % 10;
    num2 = (number / 100) % 10;
    num3 = (number / 1000) % 10;

    j = 0;
    Dtime = 1000;  // 각 자리당 1ms

    // 5회 반복으로 충분히 보임
    for (int cycle = 0; cycle < 5; cycle++) {
        // 4번째 자리 (천의자리) - PTD11
        PTD->PSOR |= (1<<8) | (1<<9) | (1<<10);   // D8~D10 OFF
        PTD->PCOR |= (1<<11);                      // D11 ON
        num_prob6(num3);
        delay_us(Dtime);
        PTD->PSOR |= (1<<11);                      // D11 OFF

        // 3번째 자리 (백의자리) - PTD10
        PTD->PSOR |= (1<<8) | (1<<9) | (1<<11);   // D8,D9,D11 OFF
        PTD->PCOR |= (1<<10);                      // D10 ON
        num_prob6(num2);
        delay_us(Dtime);
        PTD->PSOR |= (1<<10);                      // D10 OFF

        // 2번째 자리 (십의자리) - PTD9
        PTD->PSOR |= (1<<8) | (1<<10) | (1<<11);  // D8,D10,D11 OFF
        PTD->PCOR |= (1<<9);                       // D9 ON
        num_prob6(num1);
        delay_us(Dtime);
        PTD->PSOR |= (1<<9);                       // D9 OFF

        // 1번째 자리 (일의자리) - PTD8
        PTD->PSOR |= (1<<9) | (1<<10) | (1<<11);  // D9,D10,D11 OFF
        PTD->PCOR |= (1<<8);                       // D8 ON
        num_prob6(num0);
        delay_us(Dtime);
        PTD->PSOR |= (1<<8);                       // D8 OFF
    }
}


/* ========== 키패드 스캔 함수 ========== */

uint32_t KeyScan(void) {
    /*
    3×4 키패드 스캔
    반환값: 1~9, 0, 11(*), 12(#), 또는 0 (키 없음)
    */
    uint32_t Kbuff = 0;
    Dtime = 10;

    // 모든 행 LOW
    PTD->PCOR |= (1<<12) | (1<<14) | (1<<15);

    // 행0 (PTE12) 스캔
    PTD->PSOR |= (1<<12);
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 1;
    if (PTD->PDIR & (1<<1)) Kbuff = 2;
    if (PTD->PDIR & (1<<2)) Kbuff = 3;
    if (PTD->PDIR & (1<<3)) Kbuff = 11;  // *
    PTD->PCOR |= (1<<12);

    // 행1 (PTE14) 스캔
    PTD->PSOR |= (1<<14);
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 4;
    if (PTD->PDIR & (1<<1)) Kbuff = 5;
    if (PTD->PDIR & (1<<2)) Kbuff = 6;
    if (PTD->PDIR & (1<<3)) Kbuff = 12;  // #
    PTD->PCOR |= (1<<14);

    // 행2 (PTE15) 스캔
    PTD->PSOR |= (1<<15);
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 7;
    if (PTD->PDIR & (1<<1)) Kbuff = 8;
    if (PTD->PDIR & (1<<2)) Kbuff = 9;
    if (PTD->PDIR & (1<<3)) Kbuff = 0;
    PTD->PCOR |= (1<<15);

    return Kbuff;
}


/* ========== 부저 제어 함수 ========== */

void beep(uint32_t ms) {
    /*
    부저 울림 (Active-high)
    */
    PTD->PSOR |= (1 << 12);  // HIGH: 부저 울림
    delay_ms(ms);
    PTD->PCOR |= (1 << 12);  // LOW: 부저 무음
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

    // 초기값 설정
    key_count = 0;
    Seg_out_4digit(0);  // 초기 표시: 0000

    // 무한 루프
    while (1) {
        uint32_t key = KeyScan();

        if (key == 11) {  // '*' 키: 초기화
            key_count = 0;
            for (int i = 0; i < 4; i++) key_buffer[i] = 0;
            Seg_out_4digit(0);
            beep(50);  // 짧은 비프음
            delay_ms(50);

        } else if (key >= 0 && key <= 9 && key_count < 4) {  // 숫자 입력 (0~9, 최대 4자리)
            key_buffer[key_count] = key;
            key_count++;

            // 부저 신호: 일반 입력 50ms
            beep(50);
            delay_ms(50);

            // 현재까지 입력된 숫자를 세그먼트에 표시
            uint32_t display_num = 0;
            for (int i = 0; i < key_count; i++) {
                display_num = display_num * 10 + key_buffer[i];
            }
            Seg_out_4digit(display_num);

            // 4자리 모두 입력된 경우: 특별 신호 + 자동 초기화
            if (key_count == 4) {
                beep(200);  // 200ms 특별 부저 울림
                delay_ms(500);  // 0.5초 대기 후 자동 초기화
                key_count = 0;
                for (int i = 0; i < 4; i++) key_buffer[i] = 0;
                Seg_out_4digit(0);
            }
        }
        // key == 12 (#) 또는 key_count == 4인 경우는 자동 처리됨
    }

    return 0;
}
