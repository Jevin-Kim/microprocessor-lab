# 3강. C 코드 강의와 디버깅 / GPIO 동작을 위한 하드웨어 설정

> ⭐ = 시험 출제 가능성 높음  /  ⭐⭐ = 매번 출제 (volatile, 레지스터 표)
> 출처: 부록03_c_programing.pdf, 3·4주차 노트, GPIO·PCR·PCC 자료, PDOR vs PSOR.pdf

---
# PART A. 임베디드 C 프로그래밍 (부록03)

## A-1. 기본 자료형 ⭐
| 형 | 크기 | 비고 |
|---|---|---|
| char | 8bit | |
| short | 16bit | |
| int | 32bit | |
| long | 32bit | |
| float | 32bit | 상수 `12.34f` = float, `12.34` = **double** 상수 |
| double | 64bit | |
- 정수형은 **크기+부호**(signed/unsigned), 부동소수점은 크기만.
- **stdint.h** 표준형: `int8_t, int16_t, int32_t, uint8_t, uint16_t, uint32_t`.
- 변수 선언은 **코드 블록 맨 위**에 한다 (C99 이전 규칙).
- **C++ 기능(new, delete, class) 사용 불가**.

## A-2. 함수와 프로토타입
```c
int Sum (int a, int b);          /* 프로토타입: 이름, 매개변수, 반환형을 미리 선언 */
void main() { c = Sum(2, 5); }   /* 호출 */
int Sum (int a, int b) { return (a + b); }   /* 정의 */
```

## A-3. ⭐⭐ volatile (매 시험 출제)
**정의**: 컴파일러에게 *"이 변수는 프로그램 외부 요인으로 언제든 값이 바뀔 수 있으니 **최적화에서 제외**하고, **접근할 때마다 항상 실제 메모리에서 읽고 쓰라**"*고 알리는 한정자.

**왜 필요한가 (답안 틀)**
1. 컴파일러는 반복 사용되는 변수를 내부 **레지스터에 캐싱**하며 읽기/쓰기를 최적화한다.
2. 그러나 임베디드에서는 **소프트웨어 동작 없이도 값이 바뀐다** (예: 스위치 입력을 나타내는 **메모리 맵 레지스터**).
3. volatile이 없으면 처음 읽은 값을 계속 쓰므로 **하드웨어 변화가 반영되지 않는다**.
4. `volatile unsigned char var_name;` → **매번 메모리에서 로드/스토어**.

**최적화 예시 (실험 3)**
```c
int i = 0;             // volatile 없음 → 최적화로 while 삭제, i = 10 으로 대체
while (i < 10) i++;

volatile int i = 0;    // volatile → 반복마다 메모리 접근, while 유지
```
- `void delay_ms(volatile int ms)` 처럼 지연 코드, 하드웨어 플래그를 **while로 폴링**하는 코드에서 필수.
- volatile은 원자성(atomic)을 보장하지 않는다.

## A-4. const
- 읽기 전용 변수: `uint16_t const max_temp = 1000;`
- **메모리 맵 레지스터가 const(읽기 전용)이지만 하드웨어에 의해 바뀔 수 있으면 `volatile const`**.
- NXP 약칭 ⭐:
```c
#define __I   volatile const   /* read only  */
#define __O   volatile         /* write only */
#define __IO  volatile         /* read/write */
```

## A-5. static ⭐
| 용도 | 의미 |
|---|---|
| **파일 범위 static** (전역 변수/함수) | 접근 범위를 **해당 파일로 제한** → 다른 파일과 이름 충돌 없음 |
| **함수 내부 static** (지역 변수) | **영속적 메모리**, **함수 호출 사이에 값 유지** (`static int x = 2;`) |

## A-6. 전역 변수
- 모든 파일에서 보임(프로그램 범위). 남용하면 유지보수 곤란. 지역화하려면 `static`.

## A-7. ⭐ 포인터
- **포인터 = 주소를 저장하는 변수**. S32K144에서 크기 = **4바이트**.
- **`&`** 주소 연산자 / **`*`** 역참조.
```c
int x, y;  int *ptr;
x = 5;  ptr = &x;     /* ptr = x 의 주소 */
y = *ptr;             /* y = 5 */
*ptr = 6;             /* x 가 6 */
```
**레지스터 주소를 포인터로 접근**
```c
volatile uint32_t *p;
p = (volatile uint32_t *) 0x30610000;
*p = 0x7FFFFFFF;
```
- **포인터 연산**: `int *p = (int*)0x1000; p++ → 0x1004; p+3 → 0x100C`. `p[i] = *(p+i)`.

## A-8. 구조체 ⭐
```c
struct time { int hour, minute, second; };
struct time current_time;  struct time *pcurrent_time;
current_time.hour = 12;          /* '.' : 구조체 변수 */
pcurrent_time = &current_time;
pcurrent_time->minute++;         /* '->' : 구조체 포인터 */
```
- 구조체 멤버 배치 = 주변장치 **메모리 맵의 레지스터 배치** → `PTD->PDDR`.

## A-9. 비트 연산 ⭐
| 목적 | 식 |
|---|---|
| n번째 비트 마스크 | `1U << n` |
| 비트 **검사** | `value & mask` (0이 아니면 1) |
| 비트 **세트** | `value \|= mask` |
| 비트 **클리어** | `value &= ~mask` |
| 필드(MUX 3비트) 변경 | `&= ~(0b111<<8)` 후 `\|= (1<<8)` |
- 레지스터 전체를 `=`로 덮어쓰면 다른 설정이 날아감 → 필요한 비트만 수정.

## A-10. #define (직접 주소 방식)
```c
#define PCC_BASE   0x40065000
#define PCC_PORTC  *((volatile unsigned*)(PCC_BASE + 0x12c))
#define CGC_BIT    30
```
- 주소를 포인터로 캐스팅 후 역참조. 전처리기가 기호를 값으로 **치환**.

## A-11. 표준 디바이스 헤더 방식 (`device_registers.h`)
- 제조사 헤더에 주변장치 주소, 구조체 타입, 필드 마스크 매크로 포함 → `PORTC->PCR[12]`, `PTD->PDDR`.
- 매크로: `PORT_PCR_MUX(1)`, `PCC_PCCn_CGC_MASK`, `PCC_PORTD_INDEX`, `PORT_PCR_PFE(1)`, `PORT_PCR_PE(1)`, `PORT_PCR_PS(0)`.
- 학습 순서: 직접 비트 연산으로 원리 이해(실험 2) → 표준 헤더 사용(실험 3~).
- 반복 쓰는 주소·핀 정의를 **사용자 헤더 파일로 분리**하고 `#include`로 재사용 가능(예: test_led.h). 표준 헤더 매크로는 인자를 지정 위치로 시프트+마스크하는 식을 전처리 단계에서 치환.
- 헤더의 `volatile`은 제공된 정의를 따른다(레지스터는 컴파일러가 제거·캐시하면 안 되는 접근).
- 포트 베이스 주소를 GPIO **구조체 포인터**로 정의 → `PORTC->PDDR` 형태. 포인터는 주소, 멤버는 그 주소 기준 레지스터 위치.

---
# PART B. GPIO 사용을 위한 하드웨어 설정

## B-1. ⭐⭐ GPIO 설정 순서 (필수 암기)
| 단계 | 할 일 | 레지스터 | 코드 |
|---|---|---|---|
| **1. 클록 활성화** | 포트에 클록 공급 | **PCC** (CGC bit 30) | `PCC->PCCn[PCC_PORTD_INDEX] \|= PCC_PCCn_CGC_MASK;` |
| **2. 핀 기능 선택** | 핀을 GPIO로 | **PCR** (MUX=001) | `PORTD->PCR[n] = PORT_PCR_MUX(1);` |
| **3. 방향 설정** | 입력 0 / 출력 1 | **PDDR** | `PTD->PDDR \|= 1<<n;` / `&= ~(1<<n);` |
| **4. 입출력 사용** | 읽기/쓰기 | PDIR / PSOR·PCOR·PTOR | `PTD->PDIR & (1<<n)`, `PTD->PSOR \|= 1<<n;` |
- 프로그램 구조: **Configuration → PORT init → Function init → Loop**.
- 사용 전 **명시적으로** 설정 (초기값 가정 금지). 클록이 꺼진 포트는 동작하지 않음.
- 시스템 클록/WDOG 초기화는 5강.

## B-2. ⭐⭐ 주요 레지스터 표 (시험 반드시 출제)
**기준 주소 (S32K144)**
| 모듈 | 기준 주소 | 비고 |
|---|---|---|
| **PCC** | `0x4006_5000` | PORTA +0x124, PORTB +0x128, **PORTC +0x12C**, **PORTD +0x130**, PORTE +0x134 |
| **PORTA~E** (PCR) | A `0x4004_9000`, B `0x4004_A000`, **C `0x4004_B000`**, **D `0x4004_C000`**, E `0x4004_D000` | PCR[n] = 기준 + **4×n** |
| **GPIOA~E** | A `0x400F_F000`, B `0x400F_F040`, **C `0x400F_F080`**, **D `0x400F_F0C0`**, E `0x400F_F100` | 0x40 간격 |

**⭐ 핵심 레지스터**
| # | 레지스터 | 풀네임 | 오프셋 | 접근 | 기능 | 예 / 포인트 |
|---|---|---|---|---|---|---|
| 1 | **PCC** | Peripheral Clock Controller | 포트별 (C 0x12C, D 0x130) | R/W | 주변장치 **클록 게이팅**. **CGC = bit 30**. PCS[26:24] = 클록 소스 (LPIT는 PCS=6) | `PCC_PORTC \|= (1<<30);` |
| 2 | **PCR** | Pin Control Register | `4×핀번호` | R/W | **핀 기능(MUX)** 선택. **MUX = bit 10~8** (000 비활성, **001 GPIO**). **PE**(bit1) 풀 enable, **PS**(bit0) 1=pull-up/0=pull-down, **PFE**(bit4) 입력 필터 | `PORTD->PCR[1] = PORT_PCR_MUX(1);` PORTC PCR12 = 0x4004B000+0x30 |
| 3 | **PDDR** | Port Data Direction | **0x14** | R/W | **0=입력, 1=출력** | D17 출력 → 0x400FF0C0+0x14 = 0x400FF0D4 |
| 4 | **PDIR** | Port Data Input | **0x10** | **RO** | 핀 **입력값 읽기** | D10 읽기 → 0x400FF0D0 |
| 5 | **PDOR** | Port Data Output | **0x00** | R/W | 포트 **출력값**(전체). Read-Modify-Write → 경쟁상태 위험 | 0x400FF0C0 |
| 6 | **PSOR** | Port Set Output | **0x04** | WORZ | 1 쓴 비트만 **출력 1** | 0x400FF0C4 |
| 7 | **PCOR** | Port Clear Output | **0x08** | WORZ | 1 쓴 비트만 **출력 0** | 0x400FF0C8 |
| (+) | **PTOR** | Port Toggle Output | **0x0C** | WORZ | 1 쓴 비트 **토글** | 깜빡임 |
- 접근 타입: **RW** 읽기/쓰기, **RO** 읽기 전용, **WORZ** 쓰기 전용(읽으면 0).
- **주소 공식**: `레지스터 주소 = 베이스 + 오프셋`, `PCR 주소 = PORT 베이스 + 4×핀번호`.
- 오프셋 암기: **PDOR 0 → PSOR 4 → PCOR 8 → PTOR C → PDIR 10 → PDDR 14**.
- PDOR vs PSOR/PCOR: PDOR는 Read-Modify-Write로 **경쟁상태** 위험, PSOR/PCOR는 **원자적**, 1 쓴 비트만 변경(0은 무시) → 평소 PSOR/PCOR 사용.

## B-3. PCR 입력 설정 ⭐
```c
PORTE->PCR[0] = PORT_PCR_MUX(1) | PORT_PCR_PFE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(0);
```
- **PFE(1)** 입력 필터, **PE(1)** 내부 풀 enable, **PS(0)** pull-down (1이면 pull-up).
- **PCR 비트 필드** (노트 필기 포함): ISF(bit24, 인터럽트 플래그·쓰기 1로 클리어), IRQC(19~16, 인터럽트 조건), LK(15), **MUX(10~8)**, DSE(6, 구동 세기), **PFE(4)**, **PE(1)**, **PS(0)**. 나머지는 리셋값 유지.
- MUX 값: **000 핀 비활성(아날로그) / 001 GPIO / 010 이후 칩 고유 기능**. 구현되지 않은 슬롯은 예약됨.
- PCR 주소 = 포트 기준주소 + 0h + **4 × 핀번호**(32비트=4바이트 배열). 예: D1 PCR = 0x4004C000 + 4×1 / 포트 D 기준 주소 0x4004C000 = D0 PCR 주소.
- 포트별 PCR 개수는 매뉴얼 표(Table 12-1)에서 확인(포트마다 다름). 주소는 `S32K1xx_Memory_Map.xlsx` 참조, 각 포트에 GPIO 레지스터가 하나씩.

![PCR 비트 필드와 MUX](./img/note_pcr_bits.png)

**⭐ PE / PS 쉽게 이해하기 (내부 풀업·풀다운)** — 정정: 수업 필기의 "0이면 pull up, 1이면 pull down"은 잘못 들은 것
- 핀 안에 **내부 저항 하나**가 있고, 스위치 두 개로 제어한다고 생각하면 쉽다.
  1. **PE (Pull Enable) = "저항을 연결할까?"** → 0: 연결 안 함(플로팅), 1: 연결함.
  2. **PS (Pull Select) = "연결한다면 어느 쪽에?"** → **1: VDD(전원) 쪽 = pull-UP**, **0: GND 쪽 = pull-DOWN**.
- 암기: **PS = 1 → Up(위, VDD), PS = 0 → Down(아래, GND)**. "1은 High라 위, 0은 Low라 아래".
- 이 설정이 정하는 것 = **아무것도 안 눌렸을 때 입력이 읽는 기본값**: pull-up이면 기본 1, pull-down이면 기본 0.
- 그래서 키패드의 `PE(1) | PS(0)` = 내부 풀다운 → 평소 0, 키가 눌려 HIGH인 열과 연결되면 1.
- ⚠ PE=0이면 PS는 무시된다(저항 자체가 없음). 실험 2~4의 보드 스위치는 보드에 **외장 저항**이 이미 있어 내부 풀을 쓰지 않는다.
- (참고: 매뉴얼의 핀 내부 회로도에서는 PE·PS가 pue·pus 신호로 표기되지만 수업·코딩에서는 쓰지 않는다.)

**GPIO 레지스터 표** (노트 필기: 쓸 만한 것은 PDOR/PSOR/PCOR 계열 + PDIR/PDDR, 폭 32비트, 리셋 0000_0000)

![GPIO 레지스터 완전 정리](./img/note_gpio_regs.png)
- 예제(슬라이드): **PDDR** D17 출력 → 0x400FF0C0+0x14 = 0x400FF0D4의 bit17에 1 / **PDOR** D17 LED → 0x400FF0C0 bit17 / **PDIR** D10 스위치 → 0x400FF0D0 bit10 읽기.

## B-4. 레퍼런스 매뉴얼 보는 법
- **Port Control and Interrupt 장**: PCR/MUX/필터/풀/IRQC. **GPIO 장**: PDOR~PDDR. **PCC 장**: **CGC(비트 30)** 게이팅, **PCS** 클록 소스.
- 주변장치 기준 주소는 메모리 맵 문서에서 찾음.

## B-5. 폴링 vs 인터럽트 ⭐
| | 폴링 | 인터럽트 |
|---|---|---|
| 방식 | 루프에서 반복 확인 | 조건(에지/레벨) 발생 시 처리 |
| 특징 | 쉽지만 CPU 계속 확인 | 계속 확인 불필요 |
- 이 수업 실습은 폴링(버튼 인터럽트는 이후 예고).
- **RGB LED 색 합성/PWM(예고)**: 여러 색 채널을 함께 켜면 빛이 합성되어 다른 색으로 보임. 이번 실습은 켜고 끄는 디지털 출력이며, **PWM은 듀티비를 조절해 밝기를 바꾸는 방식**으로 이후 확장.

## B-6. if vs if-else
- 상호 배타적 동작은 **if-else**. 독립된 if 둘은 동시에 참이 되어 출력이 겹칠 수 있음.
- `PDIR & (1<<pin)` 결과의 의미(눌림=1/0)는 풀업/풀다운에 따라 다름 → 4강.
