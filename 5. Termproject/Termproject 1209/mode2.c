/* 
 * mode2.c
 * 동작모드 2: 스톱워치 모드 (분 단위 시간 7-SEGMENT에 표시)
 * 
 * 인터럽트 핸들러는 main.c에서 관리
 * 세그먼트 출력 및 모드 로직만 포함
 */

#include "device_registers.h"
#include "clocks_and_modes.h"

// ====[전역 변수 (다른 모드와 공유)] ====
unsigned int FND_DATA[10] = {0x7E, 0x0C, 0xB6, 0x9E, 0xCC, 0xDA, 0xFA, 0x4E, 0xFE, 0xCE};
unsigned int FND_SEL[6] = {0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000};
extern unsigned int Num_time;
extern unsigned int timer_running;
extern unsigned int j;
extern unsigned int mode_number;
extern unsigned int dp_counter;

// ====[세그먼트 출력 (Mode 2)] ====
void Seg_out_Mode2(void) {
  unsigned int k = j++;
  if (j >= 6) j = 0;
  
  PTD->PCOR = 0xfff;
  
  int num_MM = Num_time / 60;
  int num_SS = Num_time % 60;
  
  PTD->PSOR = FND_SEL[k];
  
  switch(k) {
    case 0:
      PTD->PSOR = FND_DATA[num_MM / 10];
      break;
    case 1:
      PTD->PSOR = FND_DATA[num_MM % 10];
      break;
    case 2:
      PTD->PSOR = FND_DATA[num_SS / 10];
      break;
    case 3:
      PTD->PSOR = FND_DATA[num_SS % 10];
      break;
    case 4:
      PTD->PSOR = FND_DATA[0];
      break;
    case 5:
      PTD->PSOR = FND_DATA[mode_number];
      break;
  }
}

// ====[Mode 2 버튼 처리 (PORTC 핸들러에서 호출)] ====
void Handle_buttons_Mode2(unsigned int pressed_button) {
  switch(pressed_button) {
    case 1:  // SW1: 시작/정지
      timer_running = !timer_running;
      break;
    case 2:  // SW2: 리셋
      Num_time = 0;
      timer_running = 0;
      break;
  }
}
