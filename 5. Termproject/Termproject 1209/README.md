# Termproject 1209 - Refactored Architecture

## 📁 파일 구조

```
Termproject 1209/
├── init.c           # 공유 초기화 함수
├── main.c           # 메인 파일 (모드 선택 & 인터럽트 위임)
├── mode0.c          # 모드 0: 자동 밝기 조절 (조도 센서)
├── mode1.c          # 모드 1: 수동 밝기 조절 (가변저항)
├── mode2.c          # 모드 2: 스톱워치
├── mode3.c          # 모드 3: 타이머
├── clocks_and_modes.c
├── clocks_and_modes.h
├── ADC.c
├── ADC.h
└── device_registers.h
```

## 🏗️ 아키텍처 개요

### 계층 구조

```
main.c (모드 선택, 초기화 위임)
   ↓
init.c (공유 초기화 함수)
   ↓
mode0.c / mode1.c / mode2.c / mode3.c (모드별 동작)
   ↓
device_registers.h (하드웨어 레지스터)
```

### 초기화 흐름

1. **main()** → 시스템 클록 초기화
2. **main()** → mode_number에 따라 PORT 및 LPIT0 초기화
3. **init.c** → 실제 초기화 함수 실행
4. **메인 루프** → 모든 작업은 인터럽트로 처리

## 📝 파일별 설명

### init.c (공유 초기화 함수)

**목적**: 모든 모드가 사용하는 공통 초기화 코드 통합

**함수 목록**:
- `WDOG_disable()`: 시스템 기본 초기화
- `FTM_init()`: PWM(LED) 초기화
- `FTM0_CH1_PWM(int i)`: PWM 듀티 사이클 제어
- `NVIC_init_IRQs_basic()`: Mode 0,1용 기본 인터럽트 초기화
- `NVIC_init_IRQs_extended()`: Mode 2,3용 확장 인터럽트 초기화
- `LPIT0_init_basic()`: Mode 0,1용 기본 타이머 초기화
- `LPIT0_init_extended(float ch0_period, float ch1_period)`: Mode 2,3용 확장 타이머 초기화
- `PORT_init_basic()`: Mode 0,1용 기본 포트 초기화
- `PORT_init_extended()`: Mode 2,3용 확장 포트 초기화 (버튼, 세그먼트, 부저)

### main.c (통합 메인 파일)

**목적**: 모든 모드의 함수를 선언하고, 모드에 따라 올바른 초기화 및 인터럽트 헨들러 호출

**핵심 로직**:
```c
// 모드 선택에 따라 올바른 초기화 함수 호출
if (mode_number == 0 || mode_number == 1) {
    PORT_init_basic();
    LPIT0_init_basic();
} else {
    PORT_init_extended();
    LPIT0_init_extended(1.0, 0.01);
}

// 인터럽트 핸들러도 모드에 따라 위임
void LPIT0_Ch0_IRQHandler(void) {
    if (mode_number == 0) LPIT0_Ch0_IRQHandler_Mode0();
    else if (mode_number == 1) LPIT0_Ch0_IRQHandler_Mode1();
    // ...
}
```

**인터럽트 핸들러**:
- `LPIT0_Ch0_IRQHandler()`: 타이머 채널 0 인터럽트
- `LPIT0_Ch1_IRQHandler()`: 타이머 채널 1 인터럽트 (Mode 2,3만)
- `PORTC_IRQHandler()`: 버튼 인터럽트 (Mode 2,3만)

### mode0.c / mode1.c (ADC 기반 모드)

**공통점**:
- ADC를 통해 센서값 읽음 (조도 센서 or 가변저항)
- PWM으로 LED 밝기 조절

**차이점**:
| 항목 | Mode 0 | Mode 1 |
|------|--------|--------|
| 센서 | 조도 센서 (PTC15, ADC13) | 가변저항 (PTC14, ADC12) |
| 동작 | 자동 (밝으면 어두워짐) | 수동 |

**함수**:
- `do_mode_0() / do_mode_1()`: 메인 동작 함수
- `LPIT0_Ch0_IRQHandler_Mode0() / Mode1()`: 1초마다 ADC 변환 및 PWM 제어

### mode2.c (스톱워치)

**기능**:
- SW1: 시작/정지 토글
- SW2: 리셋 (0으로 초기화)
- 카운트업 (0 → 3600초)
- 7-세그먼트: 분:초 표시 + DP 토글 (0.5초 주기)

**핵심 로직**:
```c
if (timer_running) {
    Num_time += 1;  // 카운트업
}

// DP 토글 (500ms 주기)
dp_counter++;
if (dp_counter >= 50) {  // 50 × 10ms = 500ms
    PTD->PTOR |= (1 << 14);  // 하드웨어 토글
}
```

**인터럽트 핸들러**:
- `LPIT0_Ch0_IRQHandler_Mode2()`: 1초 주기, 시간 카운팅 + DP 토글
- `LPIT0_Ch1_IRQHandler_Mode2()`: 10ms 주기, 세그먼트 갱신 (100Hz)
- `PORTC_IRQHandler_Mode2()`: 버튼 처리

### mode3.c (타이머)

**기능**:
- SW1: 타이머 시작/중지 (Num_time > 0일 때)
- SW2: 분 증가 (+60초)
- SW3: 분 감소 (-60초)
- SW4: 초 증가 (+1초)
- SW5: 초 감소 (-1초)
- 카운트다운 (설정값 → 0)
- 종료 시 부저 울림 (100ms 간 on/off 반복)
- 7-세그먼트: 분:초 표시 + DP 토글 (0.5초 주기)

**핵심 로직**:
```c
if (!timer_running) {
    // 설정 모드: 시간 증가
    Num_time += 1;
} else {
    // 실행 모드: 카운트다운
    if (Num_time > 0) {
        Num_time -= 1;
    } else {
        // 타이머 종료
        timer_running = 0;
        buzzer_on();  // 부저 울림
    }
}
```

**인터럽트 핸들러**:
- `LPIT0_Ch0_IRQHandler_Mode3()`: 1초 주기, 타이머 카운팅 + DP 토글 + 부저
- `LPIT0_Ch1_IRQHandler_Mode3()`: 10ms 주기, 세그먼트 갱신 (100Hz)
- `PORTC_IRQHandler_Mode3()`: 버튼 처리

## 🔄 타이머 주기

| 채널 | Mode 0,1 | Mode 2,3 |
|------|----------|----------|
| Ch0 | 1초 | 1초 |
| Ch1 | - | 10ms |

- **Ch0**: 시간 카운팅 (1초 주기)
- **Ch1**: 세그먼트 갱신 (10ms 주기, 100Hz)

## 🔌 포트 할당

### PORTC (버튼 & 부저)
| 핀 | 기능 | 모드 |
|----|------|------|
| PTC1 | SW1 (모드/시작/정지) | 2,3 |
| PTC2 | SW2 (리셋/분+) | 2,3 |
| PTC3 | SW3 (분-) | 3 |
| PTC5 | SW4 (초+) | 3 |
| PTC6 | SW5 (초-) | 3 |
| PTC7 | 부저 | 3 |

### PORTD (세그먼트 & LED)
| 핀 | 기능 |
|----|------|
| PTD1~7 | 7-세그먼트 데이터 (a~g) |
| PTD8~13 | 7-세그먼트 선택 (6개 디지털) |
| PTD14 | DP (콜론 기호) |
| PTD16 | LED PWM (FTM0_CH1) |

## ⚙️ 클록 계산

**시스템 클록**: 80MHz

**LPIT0 계산**:
```
TVAL = period_seconds × 80,000,000
예: 1초 = 1 × 80,000,000 = 80,000,000
예: 10ms = 0.01 × 80,000,000 = 800,000
```

## 💡 주요 개선사항

✅ **코드 중복 제거**: 공유 함수를 `init.c`로 통합
✅ **모듈화**: 각 모드별 독립적인 파일 (확장성 개선)
✅ **인터럽트 위임**: `main.c`에서 중앙 집중식 관리
✅ **하드웨어 토글**: `PTD->PTOR` 사용으로 DP 토글 (더 효율적)
✅ **매개변수화**: `LPIT0_init_extended(ch0, ch1)`로 타이머 주기 조절 가능

## 🚀 향후 개선 계획

- [ ] Mode 0,1,2,3을 `.h` 파일로 변환 (현재는 `.c`)
- [ ] 모드 전환 로직 구현 (SW1 장시간 누름 감지)
- [ ] 에러 처리 추가
- [ ] 테스트 케이스 작성

## 📌 사용 방법

### 컴파일
```bash
# IDE에서 다음 파일들을 프로젝트에 포함:
- init.c, main.c, mode0.c, mode1.c, mode2.c, mode3.c
- clocks_and_modes.c, ADC.c
- device_registers.h, clocks_and_modes.h, ADC.h
```

### 모드 변경
`main.c`의 `mode_number` 초기값을 변경:
```c
int main(void) {
  mode_number = 2;  // 스톱워치 모드 시작
  // ...
}
```

---

**작성일**: 2024-12-09
**프로젝트**: 마이크로프로세서 실습 (Term Project)
