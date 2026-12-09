# 2강. Keil µVision 프로젝트 사용법 · 스위치/LED 실습(실험 1) · 빌드와 디버그

> ⭐ = 시험 출제 가능성 높음
> 출처: 카일 마이크로 비전 실행 루틴.md, ARM 개발환경 소개 및 실험1.pdf, 2주차 강의 복습 노트.md, 3주차 노트(Keil 부분), PDOR vs PSOR.pdf
> (노트에 따르면 교수님: **어셈블리 코드는 시험에 출제하지 않고 C 중심** → 어셈블리는 흐름만 정리)

## 1. 개발 환경 한눈에 보기
| 항목 | 내용 |
|---|---|
| 보드 | **NXP S32K144 EVB** (ARM **Cortex-M4F**, 최대 약 112MHz, Flash 512KB, SRAM 64KB, 32비트) |
| IDE | **Keil µVision (MDK v5)** , 컴파일러 AC6 |
| 디버거 | **PEmicro (OpenSDA)** – 인식 안 되면 **CMSIS-DAP** |
| 방식 | **Bare-metal**(OS 없이 하드웨어 레지스터 직접 제어, RTOS 미사용) |
| Cortex-M4 특징 | 32비트 고성능, Thumb 명령어, 빠른 인터럽트(NVIC), 선택적 FPU/MPU, 저전력 슬립 모드, 하드웨어 나눗셈/MAC, Serial Wire Debug |
| 코어 주변장치 | NVIC(인터럽트 컨트롤러), SCB, SysTick(**24비트 다운 카운트 타이머**), MPU(최대 8영역), FPU(IEEE754 단정밀도) |
| 비트 밴딩 | 1MB 영역의 개별 비트를 32MB의 alias 영역에서 단일 접근으로 조작 |

### µVision UI 구성
- 주요 영역: **메뉴·툴바 / 프로젝트 창 / 파일 편집 창 / Build Output 창**. 프로젝트에 추가된 소스와 설정은 **프로젝트 창**에서 확인.
- **View 메뉴**: 툴바와 각 창의 표시 여부 조절. **Edit 메뉴**: 찾기·바꾸기, 선택 영역 주석 처리, 들여쓰기.
- 파일을 디스크에 만들기만 해서는 빌드 대상에 자동 포함되지 않음 → **Add New Item / Add Existing Files**로 프로젝트에 추가. 프로젝트에서 **Remove**는 빌드 대상에서만 제외(디스크 삭제 아님).
- 강의 실습은 RTOS 없는 **베어메탈** 방식.

## 2. ⭐ Keil 프로젝트 생성 루틴 (순서 암기)
**① 프로젝트 생성 / 디바이스 선택**
1. Keil 실행 → **Project → New µVision Project…**
2. 프로젝트 폴더 생성 → 프로젝트 이름 지정 후 저장.
3. Device 선택: **NXP → S32K Series → S32K14x → S32K144 → S32K144HAxxxLHx**(최상단) → OK.
   (놓쳤다면 Project → Select Device for Target)

**② Run-Time Environment**
4. Manage Run-Time Environment: **CMSIS → CORE** 체크, **Device → Startup** 체크 → OK.

**③ Options for Target** (요술봉 아이콘 또는 **Alt+F7**)
5. **C/C++(AC6) 탭** → Include Paths → Folder Setup(...) → 프로젝트 경로의 **RTE → Device → S32K144HAxxxLHx** 폴더 추가.
6. **Linker 탭** → Scatter File(...) → **RTE → Device → S32K144_64_Flash.sct** 지정.
7. **Output 탭** → Name of Executable에 프로젝트명 확인, **Debug Information / Create HEX File / Browse Information** 3개 체크.

**④ Debug 설정**
8. **Debug 탭** → Use: **PEmicro Debugger**(안 보이면 CMSIS-DAP Debugger) → **Settings**.
9. Connection Manager: Interface = **OpenSDA Embedded Tower Debug – USB Port**, Device = **S32K144F512M15** 확인 → OK.

**⑤ 소스 추가**
10. Project 창의 **Source Group 1** 우클릭 →
    - 새 파일: **Add New Item to Group…**
    - 기존 파일: **Add Existing Files to Group…** (.c / .s)

> 암기용 한 줄: **새 프로젝트 → 디바이스(S32K144) → RTE(CORE, Startup) → Options(Include, Scatter, Output, Debug) → 소스 추가 → 빌드 → 디버그**
> ⚠ 파일이 폴더에 있다고 빌드 대상은 아님 → 프로젝트 트리에 포함됐는지 확인. 프로젝트에서 Remove는 디스크 삭제가 아님.

**설정이 의미하는 것**
- Include 경로: 컴파일러/어셈블러가 MCU 헤더를 찾기 위함.
- Scatter 파일(.sct): 링커가 타깃의 **메모리 배치**에 맞춰 이미지를 구성할 때 참조.
- 프로젝트마다 **Startup 파일**이 있음: **Reset_Handler**(리셋 버튼을 누를 때마다 실행)에서 시작 → `__main` → `main()`. 스택/힙 크기, **리셋 벡터 및 모든 인터럽트 벡터** 정의.
- 빌드 오류 시(어셈블리 실험): `startup_S32K144.s` 내 **"IMPORT main" 부분 주석 처리**. (main 정의가 2개면 중복 정의 링크 오류, startup이 참조하는 main이 없어도 링크 오류)

## 3. ⭐ 빌드 · 다운로드 · 디버그 개념
| 용어 | 설명 |
|---|---|
| 컴파일/어셈블 (Translate) | 각 소스 파일 → 목적 코드(.o) |
| 링크 (Link) | 목적 코드 + 라이브러리 결합 → 실행 파일(.axf) |
| **Build (F7)** | **변경된 파일만** 컴파일하고 링크 |
| Rebuild All | 모든 소스를 **전체 다시** 빌드 |
| Flash 다운로드 | **디버깅 정보 없는** 이미지를 Flash에 기록. 리셋 후 디버거 없이 실행 가능 |
| **Start Debug Session** | **디버깅 가능한 코드**를 기록하고 디버거 시작 |
| Flash Erase | 프로그램 메모리의 코드 삭제 |
- Object 폴더: `.o`, `.axf` 생성 / Listing 폴더: 맵(.map) 등 확인용 정보.
- **Startup 코드**는 실행 전 초기화를 하고 진입점(main)으로 흐름을 넘김. 수업에서는 SDK가 제공하는 Startup을 프로젝트에 포함해 사용(직접 작성 X).
- Flash 다운로드 후 **리셋하면 디버거 없이 실행** 가능. 디버깅 중 Run은 **F5**.
- 소스 수정 → **다시 Build → 다시 다운로드**해야 새 프로그램이 동작. 이전 코드가 계속 돈다면 기록 여부 확인.
- 디버그 연결 시 Connect → Hotsync 선택(노트 필기).

## 4. ⭐⭐ 디버그 탭/세션에서 할 수 있는 것 (기출)
**실행 제어**
| 기능 | 설명 |
|---|---|
| Start/Stop Debug Session | 디버그 세션 진입/종료 |
| **Reset** | 타깃 MCU 초기화 |
| **Run (F5) / Stop** | 프로그램을 실시간 실행 / 정지 |
| **Step Into** | 한 명령(문장) 실행. 함수 호출이면 **함수 내부로 진입** |
| **Step Over** | 함수 호출을 **내부로 들어가지 않고** 실행한 뒤 다음 문장으로 |
| **Step Out** | 현재 함수/서브루틴을 **빠져나옴** |
| **Breakpoint** | 지정 위치까지 실행 후 멈춤 → 그 위치부터 단계별 관찰 |

**관찰 창**
| 창 | 용도 |
|---|---|
| **Watch / Locals** | 변수 값 확인 (예: Locals에서 `counter`가 반복마다 증가하는 것 관찰) |
| **Registers** | CPU 레지스터(R0~R15, PC 등) 확인 |
| **Memory** | 메모리/주변장치 주소의 값 확인 |
| **Disassembly** | 현재 실행 중인 어셈블리 명령 확인 |
- 디버거로 **레지스터 창, 브레이크포인트**를 이용해 코드 흐름과 입출력 상태를 확인.
- 동작이 예상과 다를 때 점검: ① 핀 번호가 PCR·PDDR·입출력 코드에 일관되는가 ② 풀업/풀다운 입력 논리, LED active-low ③ 파일이 프로젝트에 포함됐는가/다시 빌드했는가/보드에 기록됐는가 ④ 여러 if가 동시에 참이 되어 출력이 겹치지 않는가.

## 5. 실험 1: 스위치·LED (어셈블리) 요약
- 목표: **SW2로 Blue LED ON/OFF** (실험 1-1), SW2로 Red LED(1-2), **SW2 누르면 Red ON, 떼면 Blue ON**(1-3).
- 흐름도: **Clock 설정 → GPIO Switch 설정(입력) → GPIO LED 설정(출력) → 무한 루프(입력 확인 → LED 제어)**
- 어셈블리 구조: `Label  opcode  operand ; comment`. 지시어(Directive): `EXPORT/GLOBAL`(다른 파일에서 접근), `IMPORT`, `END`, `EQU`(상수 이름 지정), `DCB/DCW/DCD`. 지시어는 명령어가 아니라 어셈블 과정을 제어.
- 주요 주소 정의(EQU): PCC_BASE=0x40065000, PCC_PORTC=+0x12C, PCC_PORTD=+0x130, CLOCK_EN=0x40000000(CGC 비트 30), PORTC_PCR12 = 0x4004B000+0x30, PORTD_PCR0 = 0x4004C000, GPIOC=0x400FF080, GPIOD=0x400FF0C0.
- 핵심 명령: `BIC`(AND NOT, 비트 클리어), `ORR`, `LSLS`(논리 왼쪽 시프트) 후 `BMI`(음수면 분기)로 스위치 비트 검사. → 주소/레지스터 상세는 **3강** 참조.

## 6. 하드웨어 사용 시 주의 (분산된 정보 모음)
- **디버거가 사용하는 핀(PTA6, PTA7)은 GPIO 입력/출력으로 쓰지 않는다** (2주차 노트). 디버그 연결을 방해하기 때문.
- 온보드 RGB LED 핀(**PTD0 Blue, PTD15 Red, PTD16 Green**)과 온보드 스위치 핀(**PTC12 SW2, PTC13 SW3**)은 보드에 이미 연결 → 외부 보드 실험에서 같은 핀을 다른 용도로 쓰면 충돌 (노트 필기: "D0, D15, D16은 보드 LED와 연결되어 있어서 쓰면 안 됨"). 외부 입출력 보드 실험(5주차)은 **PTD1~PTD10**만 사용.
- 핀은 초기 상태가 원하는 값이라고 가정하지 말고 **명시적으로 설정**(클록, MUX, 방향).

## 7. PDOR vs PSOR/PCOR ⭐
| 레지스터 | 용도 | 장점 | 단점 |
|---|---|---|---|
| **PDOR** | 포트 전체 출력 상태를 한 번에 읽고 쓰기 | 전체 제어가 편리 | **Read-Modify-Write → Race Condition(경쟁상태)** 위험 (읽는 사이 인터럽트 발생 시) |
| **PSOR / PCOR** | 특정 핀만 Set / Clear | **원자적(Atomic)**, 1을 쓴 비트만 변경, 0은 무시 | 한 번에 한쪽(HIGH 또는 LOW)만 가능 |
- 인터럽트가 많거나 멀티태스킹 환경에서는 PSOR/PCOR 사용 권장. (PTOR = 토글)

## 8. 관련 개념 짧게 (2주차)
- 임베디드 시스템 = 특정 목적을 위해 SW가 내장된 시스템(냉장고, ATM…). MCU = CPU+메모리+I/O 한 칩.
- 명령어 처리 사이클: **Fetch → Decode → Execute**. (개요는 1강 참고)
- **폴링**(CPU가 주기적으로 상태 확인) vs **인터럽트**(이벤트 발생 시 CPU에 알림, 대기 중 CPU 효율↑). 이 수업 실습은 **폴링** 방식.
- 개발 순서: 개념 이해 → 레지스터 설정 → GPIO 입출력 → 빌드/다운로드 → 디버깅.
