#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.

void PORT_init(void) {	//포트 초기화 
    // 1.Port D (LED) 클락 인에이블 (D1~D10 만을 입출력 핀으로 쓸 것이므로)
    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK; 
    
		// 2. 입력 : 5개의 스위치 (D1~5)
	for (int n=1; n<=5; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정
		PTD->PDDR &= ~(1<<n);          		// 0을 써서 입력 방향으로 설정. <&= ~(1<<핀번호) 형태이다.> 암기*/
	}

	// 3. 출력 : 5개의 LED (D6,7,8,9,10)
	for (int n=6; n<=10; n++) { //for 문을 써서 가독성을 높였다.
    PORTD->PCR[n] = PORT_PCR_MUX(1);  // MUX를 1로 하여 GPIO 모드로 설정 
		PTD->PDDR |= (1<<n);          		// 1을 써서 출력 방향으로 설정. |= (1<<핀번호) 형태이다.> 암기
		PTD->PSOR |= (1<<n);              // 초기 상태를 1로 만들어 LED 끄기 
	}		
		
}

void control_led_by_switch(int n, int m) {
    /* n: 스위치 핀 번호 (Port D)
       m: LED 핀 번호 (Port D) */
    if(!(PTD->PDIR & (1 << n))) {
        PTD->PCOR |= (1 << m);  /* 스위치가 눌리면 LED 켜기 */
    } else {
        PTD->PSOR |= (1 << m);  /* 스위치를 떼면 LED 끄기 */
    }
}

int main(void) {
  PORT_init(); 
	while(1){
		control_led_by_switch(1, 6);
		control_led_by_switch(2, 7);
		control_led_by_switch(3, 8);
		control_led_by_switch(4, 9);
		control_led_by_switch(5, 10);
	}

    return 0;
}