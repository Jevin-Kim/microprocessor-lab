/*
## 문제 2: 딜레이 + LED 패턴 (15점)

### 문제 설명

다음과 같은 패턴으로 PTD6 LED를 제어하라:
- **1번 스위치(PTD1) 누름** → LED 500ms ON, 500ms OFF를 3회 반복
- 반복이 끝나면 상태 대기

### 요구사항

1. `delay_ms()` 함수를 사용하여 타이밍 제어
2. 필요한 전역변수: `int lpit0_ch0_flag_counter = 0;`
3. LPIT0 타이머 초기화 함수 `LPIT0_init()` 필수 포함
4. 스위치 입력이 안정화될 때까지 약 20ms 대기 후 상태 검사 (디바운싱)

### 예상 동작

```
[스위치 눌림 감지]
→ LED ON (500ms) → OFF (500ms) → ON (500ms) → OFF (500ms) → ON (500ms) → OFF (500ms)
→ 대기 상태로 복귀
*/

#include "device_registers.h"   // 표준 헤더파일 (레지스터 구조체 + 매크로)
#include "clocks_and_modes.h"   // 클럭/타이머 헤더 (.h와 .c 모두 폴더에 넣어야 함)

int lpit0_ch0_flag_counter = 0;  // LPIT0 타임아웃 카운터 (delay_ms/delay_us 필수)
void PORT_init(void) {  //포트 초기화 
    // PORT D 클럭 인에이블
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;  
    // 입력 : 스위치 (D1)
    PORTD->PCR[1] = PORT_PCR_MUX(1);  // D1 gpio 모드 
    PTD->PDDR &= ~(1 << 1);    // 입력(input)으로 설정   ← 0을 쓴다
    //  출력: LED 
    PORTD->PCR[6] = PORT_PCR_MUX(1);  // D2 gpio 모드 
    PTD->PDDR |= (1 << 6);    // 출력으로 설정   ← 1을 쓴다
}

void WDOG_disable(void){
    WDOG->CNT = 0xD928C520;     /* 워치독 잠금 해제 */
    WDOG->TOVAL = 0x0000FFFF;   /* 최대 타임아웃 값 */
    WDOG->CS = 0x00002100;      /* 워치독 비활성화 */
}

void LPIT0_init(uint32_t delay){
    uint32_t timeout;
    /*!
     * LPIT 클로킹:
     * ==============================
     */
    PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);    /* 클록 소스 = 6 (SPLL2_DIV2_CLK) */
    PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK; /* LPIT0 레지스터에 클록 활성화 */

    /*!
     * LPIT 초기화:
     */
    LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;  /* DBG_EN-0: 디버그 모드에서 타이머 채널 정지 */
                                        /* DOZE_EN=0: DOZE 모드에서 타이머 채널 정지 */
                                        /* SW_RST=0: SW 리셋이 타이머 채널, 레지스터를 리셋하지 않음 */
                                        /* M_CEN=1: 모듈 클록 활성화 (다른 LPIT0 레지스터 작성 허용) */

    timeout = delay * 40000;

    LPIT0->TMR[0].TVAL = timeout;   /* 채널 0 타임아웃 기간: 40M 클록 */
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

void delay_ms(volatile int ms){
    LPIT0_init(ms); /* LPIT0 초기화 */
    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0);  /* LPIT0 CH0 플래그 대기 */
    lpit0_ch0_flag_counter++;   /* LPIT0 타임아웃 카운터 증가 */
    LPIT0->MSR |= LPIT_MSR_TIF0_MASK;   /* LPIT0 타이머 플래그 0 제거 */
}

int main (){
    WDOG_disable();        // ← 이 줄 추가!
    SOSC_init_8MHz();        // 외부 오실레이터 8MHz
    SPLL_init_160MHz();      // SPLL 160MHz (8MHz SOSC 기반)
    NormalRUNmode_80MHz();   // sysclk/core 80MHz, bus 40MHz, flash 20MHz
    PORT_init();
    PTD->PSOR |= (1 << 6);   // LED OFF (1 출력)

    while(1){
        if(!(PTD->PDIR & (1 << 1))){  // 스위치 눌림 감지 (D1){
            for (int i=0; i<3; i++){
                PTD->PCOR &= ~(1 << 6);   // LED 출력 비활성화
                delay_ms(500);   // 500ms 지연
                PTD->PSOR |= (1 << 6);
                delay_ms(500);   // 500ms 지연
            }
        }else{ // 스위치 안눌림
            PTD->PSOR |= (1 << 6);   // LED OFF (1 출력)
        }
    
    }
    return 0;
}