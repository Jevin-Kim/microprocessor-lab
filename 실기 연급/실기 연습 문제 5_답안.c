/*
## 문제 5: LED 시퀀스 제어 (20점)

### 문제 설명
8개의 LED(PTD2~D9)를 순차적으로 점등/소등하는 시퀀스를 구현하라.

### 동작 요구사항
1. **스위치(PTD1) OFF 상태**:
   - LED를 좌→우 방향으로 이동 (PTD2→PTD9)
   - 각 LED 점등 시간: 300ms
   - 마지막 LED 다음은 처음부터 시작

2. **스위치(PTD1) ON 상태**:
   - LED를 우→좌 방향으로 이동 (PTD9→PTD2)
   - 각 LED 점등 시간: 200ms

### 핀 할당
- PTD1: 입력 (스위치)
- PTD2~D9: 출력 (LED 8개)

### 핵심 로직
- 스위치 상태에 따라 방향(`direction`)과 딜레이(`delay_time`) 변경
- 현재 위치의 LED만 켜짐
- 위치 변경 시 이전 LED 끄고 새 위치 LED 켜기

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

    // PTD1: 입력 (스위치)
    PORTD->PCR[1] = PORT_PCR_MUX(1);  // MUX = 1: GPIO 모드
    PTD->PDDR &= ~(1 << 1);           // 입력 방향

    // PTD2~D9: 출력 (LED 8개)
    for (int n = 2; n <= 9; n++) {
        PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX = 1: GPIO 모드
        PTD->PDDR |= (1 << n);            // 출력 방향
    }

    // 초기화: 모든 LED 끄기 (1 출력 = OFF)
    for (int n = 2; n <= 9; n++) {
        PTD->PSOR |= (1 << n);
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

    /*
    LED 시퀀스 제어 상태 변수
    
    position: 현재 LED의 핀 번호 (2~9)
    direction: 이동 방향
             -1: 좌→우 (감소, 9→2)
             +1: 우→좌 (증가, 2→9)
    delay_time: 현재 LED 점등 시간 (ms)
    */
    int position = 2;       // 현재 위치 (처음은 PTD2)
    int direction = -1;     // 초기 방향: 좌→우 (감소)
    int delay_time = 300;   // 초기 딜레이: 300ms

    // 무한 루프
    while (1) {
        // 1단계: 스위치 상태 확인
        if (!(PTD->PDIR & (1 << 1))) {  // 스위치 눌림 (0)
            direction = 1;      // 우→좌 (증가)
            delay_time = 200;   // 200ms
        } else {                // 스위치 안 눌림 (1)
            direction = -1;     // 좌→우 (감소)
            delay_time = 300;   // 300ms
        }

        // 2단계: 현재 위치의 LED 켜기
        PTD->PCOR |= (1 << position);  // 0 출력 = ON (Active-low)
        delay_ms(delay_time);          // 지정된 시간만큼 표시

        // 3단계: 현재 위치의 LED 끄기
        PTD->PSOR |= (1 << position);  // 1 출력 = OFF

        // 4단계: 다음 위치 계산
        position += direction;

        // 5단계: 범위 체크 (원형 이동)
        if (position > 9) {
            position = 2;      // 우측 끝에서 좌측으로 이동
        }
        if (position < 2) {
            position = 9;      // 좌측 끝에서 우측으로 이동
        }
    }

    return 0;
}
