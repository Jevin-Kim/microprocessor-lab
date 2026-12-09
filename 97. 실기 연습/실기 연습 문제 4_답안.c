/*
## 문제 4: 키패드 제어 (20점)

### 문제 설명
3×4 키패드에서 키 입력을 스캔하고 식별하는 프로그램을 작성하라.

### 하드웨어 연결
행(ROW) - PTE12, PTE14, PTE15 (출력)
열(COL) - PTE0, PTE1, PTE2, PTE3 (입력)

### 키배치
```
행    열0  열1  열2  열3
0:  [ 1 ][ 2 ][ 3 ][ * ]
1:  [ 4 ][ 5 ][ 6 ][ # ]
2:  [ 7 ][ 8 ][ 9 ][ 0 ]
```

### 핵심 함수
1. `KeyScan()`: 키패드 스캔 및 입력 반환 (1~9, 0, *, #)

### 필수 전역변수
- `lpit0_ch0_flag_counter`: LPIT0 타이머 카운터
*/

#include "device_registers.h"
#include "clocks_and_modes.h"

/* ===== 전역변수 ===== */
int lpit0_ch0_flag_counter = 0;  // LPIT0 타이머 카운터 (delay_ms/delay_us 필수)
uint32_t Dtime = 0;              // 딜레이 시간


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
    // PORT E 클럭 인에이블
    PCC->PCCn[PCC_PORTE_INDEX] = PCC_PCCn_CGC_MASK;

    // PTE12, PTE14, PTE15: 행(출력)
    PORTE->PCR[12] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 12);  // 출력
    PORTE->PCR[14] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 14);  // 출력
    PORTE->PCR[15] = PORT_PCR_MUX(1);
    PTD->PDDR |= (1 << 15);  // 출력

    // PTE0~3: 열(입력), 풀다운 + 필터 활성화
    for (int n = 0; n <= 3; n++) {
        PORTE->PCR[n] = PORT_PCR_MUX(1) | PORT_PCR_PFE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(0);
        PTD->PDDR &= ~(1 << n);  // 입력
    }

    // 초기화: 모든 행을 LOW (비활성)
    PTD->PCOR |= (1<<12) | (1<<14) | (1<<15);
}


/* ========== 키패드 스캔 함수 ========== */

uint32_t KeyScan(void) {
    /*
    3×4 키패드를 스캔하여 눌린 키를 반환
    
    동작 원리 (행(row) 스캔):
    1. 각 행을 하나씩 HIGH로 설정 (다른 행은 LOW)
    2. 각 열의 입력을 읽음
    3. 입력이 HIGH인 열을 찾으면 해당 키 반환
    
    반환값:
    - 1~9, 0: 숫자 키
    - 11 (*): 별 키
    - 12 (#): 샵 키
    - 0: 키 없음 / 오류
    */

    uint32_t Kbuff = 0;
    Dtime = 10;  // 디바운싱 시간

    // 1단계: 모든 행을 LOW로 설정
    PTD->PCOR |= (1<<12) | (1<<14) | (1<<15);

    // 2단계: 행0 (PTE12) 스캔
    PTD->PSOR |= (1<<12);       // PTE12=1 (행0 활성)
    delay_ms(Dtime);            // 안정화 대기
    if (PTD->PDIR & (1<<0)) Kbuff = 1;   // 열0: 1
    if (PTD->PDIR & (1<<1)) Kbuff = 2;   // 열1: 2
    if (PTD->PDIR & (1<<2)) Kbuff = 3;   // 열2: 3
    if (PTD->PDIR & (1<<3)) Kbuff = 11;  // 열3: * (11로 표현)
    PTD->PCOR |= (1<<12);       // PTE12=0 (행0 비활성)

    // 3단계: 행1 (PTE14) 스캔
    PTD->PSOR |= (1<<14);       // PTE14=1 (행1 활성)
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 4;   // 열0: 4
    if (PTD->PDIR & (1<<1)) Kbuff = 5;   // 열1: 5
    if (PTD->PDIR & (1<<2)) Kbuff = 6;   // 열2: 6
    if (PTD->PDIR & (1<<3)) Kbuff = 12;  // 열3: # (12로 표현)
    PTD->PCOR |= (1<<14);       // PTE14=0 (행1 비활성)

    // 4단계: 행2 (PTE15) 스캔
    PTD->PSOR |= (1<<15);       // PTE15=1 (행2 활성)
    delay_ms(Dtime);
    if (PTD->PDIR & (1<<0)) Kbuff = 7;   // 열0: 7
    if (PTD->PDIR & (1<<1)) Kbuff = 8;   // 열1: 8
    if (PTD->PDIR & (1<<2)) Kbuff = 9;   // 열2: 9
    if (PTD->PDIR & (1<<3)) Kbuff = 0;   // 열3: 0
    PTD->PCOR |= (1<<15);       // PTE15=0 (행2 비활성)

    return Kbuff;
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

    // 무한 루프: 키패드 계속 스캔
    while (1) {
        uint32_t key = KeyScan();
        
        if (key != 0) {
            /*
            키 입력 감지됨
            
            여기서 필요한 동작:
            - 세그먼트에 키 표시
            - 부저 울리기
            - LED 점멸
            - 입력 버퍼에 저장
            등등...
            
            이 예제에서는 단순히 스캔만 수행
            */
            
            // 예시: 입력된 키만큼 LED 깜빡임 (또는 다른 피드백)
            for (int i = 0; i < key; i++) {
                delay_ms(50);
            }
        }
    }

    return 0;
}
