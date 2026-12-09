#include "device_registers.h"   // 표준 헤더파일 (레지스터 구조체 + 매크로)

void PORT_init(void) {  //포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    // 입력 : 스위치 (D1)
    PORTD->PCR[1] = PORT_PCR_MUX(1);  // D1 gpio 모드 
    PTD->PDDR &= ~(1 << 1);    // 입력(input)으로 설정   ← 0을 쓴다
    //  출력: LED 
    PORTD->PCR[6] = PORT_PCR_MUX(1);  // D2 gpio 모드 
    PTD->PDDR |= (1 << 6);    // 출력으로 설정   ← 1을 쓴다
}

void main(void) {  //메인함수
    PORT_init();
        PTD->PSOR |= (1 << 6);   // LED OFF (1 출력)

    while(1) {
        if (!(PTD->PDIR & (1 << 1))){ //스위치 눌림
            PTD->PCOR |= (1 << 6);   // LED ON  (0 출력)
        }else{
            PTD->PSOR |= (1 << 6);   // LED OFF (1 출력)
        }
    }
} 
