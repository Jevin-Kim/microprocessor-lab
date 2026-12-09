/* 
 * main.c
 * Termproject 1209 - 통합 메인 파일 (개선된 버전)
 * 
 * 아키텍처:
 * - init.c: 모든 모드가 공유하는 초기화 함수
 * - mode0.c ~ mode3.c: 각 모드 고유의 동작 로직만 포함
 * - main.c: 모드 선택, 초기화, 인터럽트 위임
 * 
 * 개선사항: 모든 인터럽트 핸들러가 main.c에 집중되어 가독성 & 유지보수성 증가
 */

#include "device_registers.h"
#include "clocks_and_modes.h"
#include "ADC.h"

// ================================================================================
// [전역 변수]
// ================================================================================
unsigned int Num_time = 0;
unsigned int timer_running = 0;
unsigned int mode_number = 0;
unsigned int prev_mode_number = 0xFF;  // 모드 변환 감지용
unsigned int j = 0;
unsigned int dp_counter = 0;
unsigned int sw1_press_count = 0;      // SW1 장시간 누름 감지용

static int lpit0_ch0_counter = 0;
static int lpit0_ch1_counter = 0;

// ================================================================================
// [초기화 함수 선언 (init.c에서 정의)]
// ================================================================================
void WDOG_disable(void);
void PORT_init_basic(void);
void PORT_init_extended(void);
void FTM_init(void);
void FTM0_CH1_PWM(int i);
void NVIC_init_IRQs_basic(void);
void NVIC_init_IRQs_extended(void);
void LPIT0_init_basic(void);
void LPIT0_init_extended(float ch0_period, float ch1_period);

// ================================================================================
// [Mode 0 함수 선언 (mode0.c에서 정의)]
// ================================================================================
void do_mode_0(void);

// ================================================================================
// [Mode 1 함수 선언 (mode1.c에서 정의)]
// ================================================================================
void do_mode_1(void);

// ================================================================================
// [Mode 2 함수 선언 (mode2.c에서 정의)]
// ================================================================================
void Seg_out_Mode2(void);
void Handle_buttons_Mode2(unsigned int pressed_button);

// ================================================================================
// [Mode 3 함수 선언 (mode3.c에서 정의)]
// ================================================================================
void Seg_out_Mode3(void);
void Handle_buttons_Mode3(unsigned int pressed_button);
void Buzzer_on_Mode3(void);

// ================================================================================
// [모드별 초기화 함수 (모드 변환 시 호출)]
// ================================================================================

void initialize_mode_0_or_1(void) {
  // Mode 0, 1: ADC 사용 (조도 센서 or 가변저항)
  PORT_init_basic();              // 기본 포트 초기화
  FTM_init();                     // PWM 초기화
  ADC_init();                     // ADC 초기화
  NVIC_init_IRQs_basic();         // 기본 인터럽트 초기화
  LPIT0_init_basic();             // 기본 타이머 초기화
}

void initialize_mode_2_or_3(void) {
  // Mode 2, 3: 스톱워치 & 타이머 (버튼 + 세그먼트 + 부저)
  PORT_init_extended();           // 확장 포트 초기화
  FTM_init();                     // PWM 초기화
  NVIC_init_IRQs_extended();      // 확장 인터럽트 초기화
  LPIT0_init_extended(1.0, 0.01); // 채널 0: 1초, 채널 1: 10ms (세그먼트 갱신)
}

void handle_mode_switch(void) {
  // 모드 변경이 감지되면 필요한 초기화 수행
  if (prev_mode_number != mode_number) {
    // 모드 변경됨!
    Num_time = 0;
    timer_running = 0;
    j = 0;
    dp_counter = 0;
    
    if (mode_number == 0 || mode_number == 1) {
      initialize_mode_0_or_1();
    } else if (mode_number == 2 || mode_number == 3) {
      initialize_mode_2_or_3();
    }
    
    prev_mode_number = mode_number;
  }
}

// ================================================================================
// [실제 인터럽트 핸들러]
// ================================================================================

// LPIT0 Channel 0 인터럽트 핸들러 (1초 주기)
void LPIT0_Ch0_IRQHandler(void) {
  LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
  lpit0_ch0_counter++;
  
  // DP 토글 (500ms 주기)
  dp_counter++;
  if (dp_counter >= 50) {  // 50 * 10ms = 500ms
    dp_counter = 0;
    PTD->PTOR |= (1 << 14);
  }
  
  // 모드별 동작
  if (mode_number == 0) {
    // Mode 0: 조도 센서 기반 LED 밝기 조절
    do_mode_0();
  } 
  else if (mode_number == 1) {
    // Mode 1: 가변저항 기반 LED 밝기 조절
    do_mode_1();
  } 
  else if (mode_number == 2) {
    // Mode 2: 스톱워치 (카운트업)
    if (timer_running) {
      if (Num_time < 3600) {
        Num_time += 1;
      } else {
        Num_time = 0;
      }
    }
  } 
  else if (mode_number == 3) {
    // Mode 3: 타이머 (카운트다운)
    if (!timer_running) {
      // 설정 모드: 카운트업
      if (Num_time <= 3600) {
        Num_time += 1;
      } else {
        Num_time = 0;
      }
    } else {
      // 실행 모드: 카운트다운
      if (Num_time > 0) {
        Num_time -= 1;
      } else {
        // 타이머 종료: 부저 울림
        timer_running = 0;
        Buzzer_on_Mode3();
      }
    }
  }
}

// LPIT0 Channel 1 인터럽트 핸들러 (10ms 주기, 세그먼트 갱신)
void LPIT0_Ch1_IRQHandler(void) {
  LPIT0->MSR |= LPIT_MSR_TIF1_MASK;
  lpit0_ch1_counter++;
  
  // 모드별 세그먼트 출력
  if (mode_number == 2) {
    Seg_out_Mode2();
  } 
  else if (mode_number == 3) {
    Seg_out_Mode3();
  }
}

// PORTC 인터럽트 핸들러 (버튼 입력)
void PORTC_IRQHandler(void) {
  unsigned int pressed_button = 0;
  
  // 버튼 감지
  if ((PORTC->ISFR & (1 << 1)) != 0) {
    pressed_button = 1;  // SW1
    
    // SW1 장시간 누름 감지 (모드 변환)
    sw1_press_count++;
    if (sw1_press_count >= 100) {  // 약 1초 (디바운싱 후 대략 1초)
      sw1_press_count = 0;
      // 모드 변환: 0 -> 1 -> 2 -> 3 -> 0
      mode_number = (mode_number + 1) % 4;
      pressed_button = 0;  // 모드 변환 시 다른 동작 무시
    }
  } else if ((PORTC->ISFR & (1 << 2)) != 0) {
    pressed_button = 2;  // SW2
    sw1_press_count = 0;
  } else if ((PORTC->ISFR & (1 << 3)) != 0) {
    pressed_button = 3;  // SW3 (Mode 3 only)
    sw1_press_count = 0;
  } else if ((PORTC->ISFR & (1 << 5)) != 0) {
    pressed_button = 4;  // SW4 (Mode 3 only)
    sw1_press_count = 0;
  } else if ((PORTC->ISFR & (1 << 6)) != 0) {
    pressed_button = 5;  // SW5 (Mode 3 only)
    sw1_press_count = 0;
  }
  
  // 모드 변경 처리 (필요시 초기화)
  handle_mode_switch();
  
  // 모드별 버튼 처리
  if (mode_number == 2) {
    Handle_buttons_Mode2(pressed_button);
  } 
  else if (mode_number == 3) {
    Handle_buttons_Mode3(pressed_button);
  }
  
  // 디바운싱
  for (volatile int i = 0; i < 100000; i++);
  
  // ISR 플래그 클리어
  PORTC->PCR[1] |= 0x01000000;
  PORTC->PCR[2] |= 0x01000000;
  PORTC->PCR[3] |= 0x01000000;
  PORTC->PCR[5] |= 0x01000000;
  PORTC->PCR[6] |= 0x01000000;
}

// ================================================================================
// [메인 함수]
// ================================================================================

int main(void) {
  // 현재 모드를 0으로 초기화
  mode_number = 0;
  prev_mode_number = 0xFF;

  // =====================================================
  // [시스템 기본 초기화 (모든 모드 공통)]
  // =====================================================
  WDOG_disable();         // 1. 시스템 기본 초기화
  SOSC_init_8MHz();       // 2. 시스템 클록 초기화
  SPLL_init_160MHz();     // 3. 시스템 클록 초기화
  NormalRUNmode_80MHz();  // 4. 시스템 클록 초기화

  // =====================================================
  // [모드별 초기화 (첫 번째 호출)]
  // =====================================================
  handle_mode_switch();  // mode_number = 0 → initialize_mode_0_or_1() 호출

  // =====================================================
  // [메인 루프]
  // =====================================================
  while(1) {
    // 모든 작업은 인터럽트로 처리됨
    
    // Mode 0, 1의 경우: 메인 루프에서 추가 처리 없음
    // (LPIT0 Ch0 인터럽트에서 ADC 변환 및 PWM 제어)
    
    // Mode 2, 3의 경우: 메인 루프에서 추가 처리 없음
    // (LPIT0 Ch0 인터럽트에서 타이머 로직)
    // (LPIT0 Ch1 인터럽트에서 세그먼트 갱신)
    // (PORTC 인터럽트에서 버튼 처리)
  }

  return 0;
}
