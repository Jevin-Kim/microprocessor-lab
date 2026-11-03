
#include "device_registers.h" //표준 헤더파일. 이제 이것만 인클루드 해놓으면 바로 편리한 메크로를 사용할 수 있다.

#define PTD0 0 								// Port D의 0번 핀 (파란색 LED에 연결됨)
#define PTC12 12							// Port C의 12번 핀 (스위치)

int main()
{
	//WDOG_disable(); // 왓치독 타이머 비활성화 (현재 주석 처리됨)
	PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;  // Port C 하드웨어 모듈에 클럭(전원/신호) 공급
	PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;	 // Port D 하드웨어 모듈에 클럭 공급
	
	PORTD->PCR[0] = PORT_PCR_MUX(1);									// Port D 0번 핀의 기능을 GPIO(일반 입출력)로 설정
	PORTC->PCR[12] = PORT_PCR_MUX(1);									// Port C 12번 핀의 기능을 GPIO로 설정
	
	PTD->PDDR |= 1<<PTD0;															// Port D 0번 핀을 '출력(Output)' 모드로 설정 (1 = 출력)
	PTC->PDDR &= ~((unsigned int)1<<PTC12);						// Port C 12번 핀을 '입력(Input)' 모드로 설정 (0 = 입력)
	
	while(1)
	{
		if(PTC->PDIR &(1<<PTC12))	 											// Port C 12번 핀의 상태(PDIR)를 읽음. 1(High)이라면? (버튼이 안 눌린 상태일 가능성 높음)
			PTD->PCOR |= 1<<PTD0; 														// Port D 0번 핀에 0(Low)을 출력 (일반적으로 Active-Low 회로에서 LED가 켜짐)
		else  																					// 0(Low)이라면? (버튼이 눌린 상태)
			PTD->PSOR |= 1<<PTD0;															// Port D 0번 핀에 1(High)을 출력 (LED가 꺼짐)
	}
}