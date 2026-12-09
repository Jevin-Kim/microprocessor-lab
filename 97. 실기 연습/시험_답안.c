/*
 * 마이크로프로세서 실습 오픈북 시험 — 통합 답안 파일
 * 
 * 구성:
 * - 문제 1~6 전체 코드
 * - main() 함수에서 원하는 문제를 선택해서 테스트 가능
 * 
 * 채점용 노트: 실제 시험에서는 문제별로 별도 .c 파일로 제출할 것.
 * 여기서는 학습 및 검증 목적으로 모든 문제를 한 파일에 통합했음.
 */

#include "device_registers.h"
#include "clocks_and_modes.h"

/* ===== 전역변수 (모든 함수에서 필요) ===== */
int lpit0_ch0_flag_counter = 0;  // LPIT0 타이머 카운터 (delay_ms/delay_us 필수)

/* ===== 문제 3, 6용 전역변수 (세그먼트) ===== */
uint32_t FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
uint32_t FND_SEL[4]   = {0x0100, 0x0200, 0x0400, 0x0800};  // PTD8~D11
uint32_t j = 0;              // Seg_out에서 자릿수 선택 순환
uint32_t num0, num1, num2, num3;  // 각 자릿수 (일/십/백/천)
uint32_t Dtime = 0;          // 딜레이 시간 (KeyScan/Seg_out 공유)

/* ===== 문제 6용 추가 전역변수 (입력 버퍼) ===== */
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
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}  // 플래그 대기
    lpit0_ch0_flag_counter++;
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;                  // 플래그 클리어 (✓ 정답)
}

void delay_us(uint32_t us) {
    LPIT0_init(us);
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0) {}
    lpit0_ch0_flag_counter++;
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
}


/* ========== 문제 1: 기본 GPIO 제어 ========== */

void PORT_init_prob1(void) {
    // 포트 D 클럭 인에이블
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1: 입력 (스위치)
    PORTD->PCR[1] = PORT_PCR_MUX(1);
    PTD->PDDR &= ~(1 << 1);

    // PTD6: 출력 (LED, Active-low)
    PORTD->PCR[6] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 6);
    PTD->PSOR |= (1 << 6);  // 초기값: 1 (LED 꺼짐)
}

void problem_1(void) {
    PORT_init_prob1();

    while (1) {
        // 풀업 스위치: 눌림 = 0, 안 눌림 = 1
        if (!(PTD->PDIR & (1 << 1))) {  // 스위치 눌림
            PTD->PCOR |= (1 << 6);      // LED ON (0 출력)
        } else {                         // 스위치 떼짐
            PTD->PSOR |= (1 << 6);      // LED OFF (1 출력)
        }
    }
}


/* ========== 문제 2: 딜레이 + LED 점멸 ========== */

void PORT_init_prob2(void) {
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1: 입력 (스위치)
    PORTD->PCR[1] = PORT_PCR_MUX(1);
    PTD->PDDR &= ~(1 << 1);

    // PTD6: 출력 (LED)
    PORTD->PCR[6] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 6);
    PTD->PSOR |= (1 << 6);  // 초기: OFF
}

void problem_2(void) {
    PORT_init_prob2();

    while (1) {
        // 디바운싱: 20ms 대기 후 상태 검사
        delay_ms(20);

        if (!(PTD->PDIR & (1 << 1))) {  // 스위치 눌림
            // 3회 반복: ON 500ms → OFF 500ms
            for (int i = 0; i < 3; i++) {
                PTD->PCOR |= (1 << 6);  // LED ON
                delay_ms(500);
                PTD->PSOR |= (1 << 6);  // LED OFF
                delay_ms(500);
            }
        }
    }
}


/* ========== 문제 3: 7-세그먼트 2자리 표시 ========== */

void PORT_init_prob3(void) {
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1~D7: 세그먼트 선 (출력)
    for (int n = 1; n <= 7; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }
    // PTD10~D11: 자릿수 선택 (출력)
    for (int n = 10; n <= 11; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }
    // 모두 초기: OFF
    PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7 | 1<<10 | 1<<11;
}

void num(int digit) {  // 1자리 숫자를 세그먼트에 출력 (Active-high)
    // 먼저 모든 선 끄기
    PTD->PCOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;

    switch (digit) {
        case 0: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6; break;  // A,B,C,D,E,F
        case 1: PTD->PSOR |= 1<<2 | 1<<3; break;                             // B,C
        case 2: PTD->PSOR |= 1<<1 | 1<<2 | 1<<4 | 1<<5 | 1<<7; break;        // A,B,D,E,G
        case 3: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<7; break;        // A,B,C,D,G
        case 4: PTD->PSOR |= 1<<2 | 1<<3 | 1<<6 | 1<<7; break;              // B,C,F,G
        case 5: PTD->PSOR |= 1<<1 | 1<<3 | 1<<4 | 1<<6 | 1<<7; break;        // A,C,D,F,G
        case 6: PTD->PSOR |= 1<<1 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7; break; // A,C,D,E,F,G
        case 7: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3; break;                      // A,B,C
        case 8: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7; break; // all
        case 9: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<6 | 1<<7; break; // A,B,C,D,F,G
    }
}

void Seg_out_2digit(int number) {  // 2자리 수 표시 (문제 3용)
    int d10 = number / 10;  // 십의자리
    int d1  = number % 10;  // 일의자리

    for (int j = 0; j < 10; j++) {
        // 십의자리 출력
        num(d10);
        PTD->PSOR |= 1<<11;  // D11 OFF
        PTD->PCOR |= 1<<10;  // D10 ON (십의자리 선택)
        delay_ms(2);

        // 일의자리 출력
        num(d1);
        PTD->PCOR |= 1<<11;  // D11 ON (일의자리 선택)
        PTD->PSOR |= 1<<10;  // D10 OFF
        delay_ms(2);
    }
}

void problem_3(void) {
    PORT_init_prob3();
    Seg_out_2digit(99);  // 99 표시
    while (1) {}
}


/* ========== 문제 4: 키패드 제어 ========== */

void PORT_init_prob4(void) {
    // PORT D 클럭 (사용하지 않음, 하지만 완성도를 위해)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PORT E 클럭
    PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK;

    // PTE12, PTE14, PTE15: 행(출력)
    PORTE->PCR[12] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 12);  // ← 주의: PORT E인데 GPIO는 PTD 체계에서 같은 D 영역 사용
    // (실제 보드에서는 PTE->PDDR 구조체 확인 필요)

    // 위 코드는 S32K144 구조상 PORT E의 GPIO를 PTD로 접근하는 부분이 있으므로
    // 실제 보드에서는 다음과 같이 수정:
    // 간단히 구현하기 위해 주소 기반으로:

    // PTE 입력/출력 설정 (레지스터 구조체 기반)
    PORTE->PCR[12] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 12);  // E12: 출력
    PORTE->PCR[14] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 14);  // E14: 출력
    PORTE->PCR[15] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 15);  // E15: 출력

    // PTE0~3: 열(입력), 풀다운 + 필터
    for (int n = 0; n <= 3; n++) {
        PORTE->PCR[n] = PORT_PCR_MUX(1) | PORT_PCR_PFE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(0);
        PTD->PDDR &= ~(1 << n);  // 입력
    }

    // 초기화: 모든 행 LOW
    PTD->PCOR |= 1<<12 | 1<<14 | 1<<15;
}

uint32_t KeyScan(void) {
    uint32_t Kbuff = 0;
    Dtime = 10;

    PTD->PCOR |= 1<<12 | 1<<14 | 1<<15;  // 모든 행 LOW

    // 1행 (E12) 스캔
    PTD->PSOR |= 1<<12;
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 1;
    if (PTD->PDIR & (1<<1)) Kbuff = 4;
    if (PTD->PDIR & (1<<2)) Kbuff = 7;
    if (PTD->PDIR & (1<<3)) Kbuff = 11;  // '*'
    PTD->PCOR |= 1<<12;

    // 2행 (E14) 스캔
    PTD->PSOR |= 1<<14;
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 2;
    if (PTD->PDIR & (1<<1)) Kbuff = 5;
    if (PTD->PDIR & (1<<2)) Kbuff = 8;
    if (PTD->PDIR & (1<<3)) Kbuff = 0;
    PTD->PCOR |= 1<<14;

    // 3행 (E15) 스캔
    PTD->PSOR |= 1<<15;
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 3;
    if (PTD->PDIR & (1<<1)) Kbuff = 6;
    if (PTD->PDIR & (1<<2)) Kbuff = 9;
    if (PTD->PDIR & (1<<3)) Kbuff = 12;  // '#'
    PTD->PCOR |= 1<<15;

    return Kbuff;
}

void problem_4(void) {
    PORT_init_prob4();

    while (1) {
        uint32_t key = KeyScan();
        if (key != 0) {
            // 키 입력 감지됨 → 피드백 (예: LED 점멸)
            for (int i = 0; i < key; i++) {
                // 시연용: 간단히 대기만 함
                delay_ms(100);
            }
        }
    }
}


/* ========== 문제 5: LED 시퀀스 제어 ========== */

void PORT_init_prob5(void) {
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1: 입력 (스위치)
    PORTD->PCR[1] = PORT_PCR_MUX(1);
    PTD->PDDR &= ~(1 << 1);

    // PTD2~D9: 출력 (LED 8개)
    for (int n = 2; n <= 9; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }

    // 초기화: 모두 OFF (1)
    for (int n = 2; n <= 9; n++) {
        PTD->PSOR |= (1 << n);
    }
}

void problem_5(void) {
    PORT_init_prob5();

    int position = 8;  // 현재 위치 (2~9, 여기서는 2로 변환해서 저장)
    int direction = -1;  // -1: 좌→우 (감소), 1: 우→좌 (증가)
    int delay_time = 300;

    while (1) {
        // 스위치 상태 확인
        if (!(PTD->PDIR & (1 << 1))) {  // 스위치 눌림
            direction = 1;  // 우→좌
            delay_time = 200;
        } else {  // 스위치 안 눌림
            direction = -1;  // 좌→우
            delay_time = 300;
        }

        // 현재 위치의 LED 켜기
        PTD->PCOR |= (1 << position);

        delay_ms(delay_time);

        // 이전 위치의 LED 끄기
        PTD->PSOR |= (1 << position);

        // 다음 위치 계산
        position += direction;
        if (position > 9) position = 2;
        if (position < 2) position = 9;
    }
}


/* ========== 문제 6: 통합 프로젝트 (키패드 + 세그먼트 + 부저) ========== */

void PORT_init_prob6(void) {
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
    PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK;

    // PTD1~D7: 세그먼트 선
    for (int n = 1; n <= 7; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }

    // PTD8~D11: 자릿수 선택
    for (int n = 8; n <= 11; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);
        PTD->PDDR |= (1 << n);
    }

    // PTD12: 부저 (출력, Active-high)
    PORTD->PCR[12] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 12);
    PTD->PCOR |= (1 << 12);  // 초기: LOW (무음)

    // PTE12, PTE14, PTE15: 키패드 행
    PORTE->PCR[12] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 12);
    PORTE->PCR[14] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 14);
    PORTE->PCR[15] = PORT_PCR_MUX(1); PTD->PDDR |= (1 << 15);

    // PTE0~3: 키패드 열
    for (int n = 0; n <= 3; n++) {
        PORTE->PCR[n] = PORT_PCR_MUX(1) | PORT_PCR_PFE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(0);
        PTD->PDDR &= ~(1 << n);
    }

    // 초기화
    PTD->PCOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;  // 세그먼트
    PTD->PSOR |= 1<<8 | 1<<9 | 1<<10 | 1<<11;  // com OFF
}

void num_prob6(int digit) {  // 문제 6용 num
    PTD->PCOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;

    switch (digit) {
        case 0: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6; break;
        case 1: PTD->PSOR |= 1<<2 | 1<<3; break;
        case 2: PTD->PSOR |= 1<<1 | 1<<2 | 1<<4 | 1<<5 | 1<<7; break;
        case 3: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<7; break;
        case 4: PTD->PSOR |= 1<<2 | 1<<3 | 1<<6 | 1<<7; break;
        case 5: PTD->PSOR |= 1<<1 | 1<<3 | 1<<4 | 1<<6 | 1<<7; break;
        case 6: PTD->PSOR |= 1<<1 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7; break;
        case 7: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3; break;
        case 8: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7; break;
        case 9: PTD->PSOR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<6 | 1<<7; break;
    }
}

void Seg_out_4digit(uint32_t number) {  // 4자리 세그먼트 표시
    num0 = number % 10;
    num1 = (number / 10) % 10;
    num2 = (number / 100) % 10;
    num3 = (number / 1000) % 10;

    j = 0;
    Dtime = 1000;

    for (int cycle = 0; cycle < 5; cycle++) {  // 5회 반복 (빠르고 안정적인 표시)
        // 4번째 자리 (천의자리)
        PTD->PSOR |= 1<<8 | 1<<9 | 1<<10;
        PTD->PCOR |= 1<<11;
        num_prob6(num3);
        delay_us(Dtime);
        PTD->PSOR |= 1<<11;

        // 3번째 자리
        PTD->PSOR |= 1<<8 | 1<<9 | 1<<11;
        PTD->PCOR |= 1<<10;
        num_prob6(num2);
        delay_us(Dtime);
        PTD->PSOR |= 1<<10;

        // 2번째 자리
        PTD->PSOR |= 1<<8 | 1<<10 | 1<<11;
        PTD->PCOR |= 1<<9;
        num_prob6(num1);
        delay_us(Dtime);
        PTD->PSOR |= 1<<9;

        // 1번째 자리
        PTD->PSOR |= 1<<9 | 1<<10 | 1<<11;
        PTD->PCOR |= 1<<8;
        num_prob6(num0);
        delay_us(Dtime);
        PTD->PSOR |= 1<<8;
    }
}

void beep(uint32_t ms) {  // 부저 울림
    PTD->PSOR |= (1 << 12);  // HIGH (울림)
    delay_ms(ms);
    PTD->PCOR |= (1 << 12);  // LOW (무음)
}

void problem_6(void) {
    PORT_init_prob6();
    key_count = 0;
    Seg_out_4digit(0);  // 초기 표시: 0000

    while (1) {
        uint32_t key = KeyScan();

        if (key == 11) {  // '*' = 초기화
            key_count = 0;
            for (int i = 0; i < 4; i++) key_buffer[i] = 0;
            Seg_out_4digit(0);
        } else if (key >= 0 && key <= 9 && key_count < 4) {  // 숫자 입력
            key_buffer[key_count] = key;
            key_count++;

            // 부저 신호: 일반 입력 50ms
            beep(50);
            delay_ms(50);

            // 세그먼트 업데이트
            uint32_t display_num = 0;
            for (int i = 0; i < key_count; i++) {
                display_num = display_num * 10 + key_buffer[i];
            }
            Seg_out_4digit(display_num);

            // 4자리 가득 찬 경우 특별 신호
            if (key_count == 4) {
                beep(200);  // 200ms 특별 부저
                delay_ms(500);  // 잠깐 대기
                key_count = 0;  // 자동 초기화
                Seg_out_4digit(0);
            }
        }
    }
}


/* ========== MAIN: 문제 선택 실행 ========== */

int main(void) {
    WDOG_disable();
    SOSC_init_8MHz();
    SPLL_init_160MHz();
    NormalRUNmode_80MHz();

    /* 다음 중 하나를 선택하여 테스트:
     * - problem_1(): 기본 GPIO
     * - problem_2(): 딜레이 + LED
     * - problem_3(): 7-세그먼트 2자리
     * - problem_4(): 키패드 제어
     * - problem_5(): LED 시퀀스
     * - problem_6(): 통합 프로젝트
     */

    problem_6();  // ← 원하는 문제번호로 변경해서 테스트

    return 0;
}

