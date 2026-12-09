Read 
Completed with input: {
  "path": "c:\\Microprocessor Experiment\\week5\\week5\\ex3-p2\\clocks_and_modes.c"
}

Read 
Completed with input: {
  "path": "c:\\Microprocessor Experiment\\week5\\week5\\ex3-p2\\ex3-p2.c"
}

Search for `WDOG|워치독|PLL|SPLL|SOSC|클럭|클록|LPIT|타이머|딜레이|delay`

아래 내용은 week5의 `clocks_and_modes.c`와 `ex3-p2.c`를 읽고 정리한 것입니다. 녹취록은 내용이 많이 깨져 있어서 코드와 S32K144 일반 지식을 위주로 설명했습니다.

## 0. 전체 그림: 왜 이 함수들이 필요한가

main의 호출 순서는 항상 아래와 같습니다.

```
WDOG_disable();          // 1. 워치독 끄기 (안 끄면 CPU가 주기적으로 리셋됨)
SOSC_init_8MHz();        // 2. 8MHz 외부 크리스털 켜기
SPLL_init_160MHz();      // 3. PLL로 8MHz를 160MHz로 증폭
NormalRUNmode_80MHz();   // 4. 시스템 클럭을 PLL로 전환하고 분주
PORT_init();             // 5. GPIO 설정
delay_ms(...)            // 6. 타이머(LPIT)로 정확한 시간 지연
```

클럭은 **크리스털(SOSC) → PLL(SPLL, 증폭) → 시스템 클럭(Core/Bus/Flash 분주)** 순으로 만들어집니다.

## 1. WDOG_disable (워치독 끄기)

워치독은 소프트웨어가 멈췄는지 감시하는 타이머입니다. 주기적으로 "나 살아있음"(refresh)을 하지 않으면 MCU를 강제 리셋합니다. 리셋 주기는 기본적으로 매우 짧아서(약 128ms) 실습 코드에서는 끄고 시작합니다.

```c
WDOG->CNT   = 0xD928C520;  // 언락 키. 이 값을 써야 설정 레지스터 쓰기가 허용됨
WDOG->TOVAL = 0x0000FFFF;  // 타임아웃 값(최대). 끌 거라 사실상 형식적
WDOG->CS    = 0x00002100;  // 제어 레지스터. EN(bit7)=0 → 워치독 비활성
```

`0x2100`은 bit13(UPDATE=1, 이후 재설정 허용)과 bit8(CMD32EN=1, 32비트 명령 사용)만 켜고 EN(bit7)은 0으로 둔 값입니다.

**암기:** 언락키 `0xD928C520` → TOVAL → CS 순서이고, 맨 앞에 쓰는 것이 CNT의 언락키입니다. 이 함수를 빼먹으면 LED가 깜빡이다가 갑자기 처음부터 재시작합니다.

## 2. clocks_and_modes.c 의 3개 함수

### (1) SOSC_init_8MHz: 외부 크리스털 발진기 켜기

```c
SCG->SOSCDIV = SOSCDIV1(1) | SOSCDIV2(1);   // SOSC 출력 분주기. 1 = ÷1 → 8MHz 그대로
SCG->SOSCCFG = RANGE(2) | EREFS_MASK;       // RANGE=2: 중간 주파수대(1~8MHz) 크리스털
                                            // EREFS=1: 외부 크리스털 사용
while (SCG->SOSCCSR & LK_MASK);             // 잠겨 있으면 대기 (잠김=쓰기 불가)
SCG->SOSCCSR = SOSCEN_MASK;                 // 발진기 Enable
while (!(SCG->SOSCCSR & SOSCVLD_MASK));     // 클럭이 안정될 때까지 대기
```

- DIV 필드는 `1 = ÷1`, `2 = ÷2`, `3 = ÷4`처럼 값 N이 ÷2^(N-1)입니다. 0은 출력 끔입니다.
- 패턴은 항상 "설정 → 활성화 → VLD(유효) 비트 대기"입니다. 클럭은 켜자마자 안정되지 않으므로 반드시 기다립니다.
- **SOSCDIV1/2의 용도:** 주변장치(LPIT 등)가 가져다 쓰는 비동기 클럭 출력입니다.

### (2) SPLL_init_160MHz: PLL 클럭 생성

```c
while (SPLLCSR & LK_MASK);          // 언락 확인
SPLLCSR &= ~SPLLEN_MASK;            // 설정 변경 전에 PLL을 먼저 끔 (꺼진 상태에서만 설정 가능)
SPLLDIV |= SPLLDIV1(2) | SPLLDIV2(3);  // 출력 분주: DIV1=÷2 → 80MHz, DIV2=÷4 → 40MHz
SPLLCFG  = SPLLCFG_MULT(24);        // 곱셈 계수 (PREDIV=0 → ÷1)
while (SPLLCSR & LK_MASK);
SPLLCSR |= SPLLEN_MASK;             // PLL Enable
while (!(SPLLCSR & SPLLVLD_MASK));  // 락(안정) 대기
```

계산식은 `SPLL_CLK = SOSC ÷ (PREDIV+1) × (MULT+16) ÷ 2` 입니다. MULT 필드의 오프셋은 +16입니다(주석의 "4+24"는 틀린 표기).

- 8MHz ÷1 = 8MHz
- ×(24+16=40) = 320MHz (VCO)
- ÷2 = **160MHz**

실습에서 중요한 값은 **SPLLDIV2 = ÷4 → 40MHz (SPLL2_DIV2_CLK)** 입니다. 이 클럭이 LPIT의 소스가 되므로 delay에서 40000이 나옵니다.

### (3) NormalRUNmode_80MHz: 시스템 클럭을 PLL로 전환

```c
SCG->SIRCDIV = SIRCDIV1(1) | SIRCDIV2(1);  // 내부 저속 RC(8MHz) 출력 분주 ÷1 (부수적 설정)

SCG->RCCR = SCS(6)         // 시스템 클럭 소스 = 6 = SPLL (1=SOSC, 2=SIRC, 3=FIRC, 6=SPLL)
          | DIVCORE(0b01)  // 코어 = 160 ÷ 2 = 80MHz   (값 N → ÷(N+1))
          | DIVBUS(0b01)   // 버스 = 80 ÷ 2 = 40MHz
          | DIVSLOW(0b10); // 슬로우/플래시 = 80 ÷ 3 ≈ 26.67MHz

while (((SCG->CSR & SCS_MASK) >> SCS_SHIFT) != 6) {}  // 실제로 SPLL로 바뀔 때까지 대기
```

RCCR의 DIV 필드는 **값 + 1**로 나눕니다. 위 SOSCDIV 계열(값-1 승수)과 헷갈리지 않아야 합니다. RCCR은 RUN 모드 클럭 제어 레지스터이고, CSR의 SCS 필드가 "현재 실제 클럭 소스"입니다.

**최종 클럭:**

| 클럭 | 주파수 |
|---|---|
| Core | 80MHz |
| Bus | 40MHz |
| Flash | 약 26.67MHz |
| LPIT 소스 (SPLLDIV2) | 40MHz |

## 3. LPIT0_init(uint32_t delay): 타이머 설정

```c
PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6);        // 1) 클럭 소스 선택: 6 = SPLLDIV2_CLK (40MHz)
PCC->PCCn[PCC_LPIT_INDEX] |= PCC_PCCn_CGC_MASK;     // 2) 클럭 게이트 열기 (모듈에 클럭 공급)
LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;                  // 3) LPIT 모듈 활성화
timeout = delay * 40000;                            // 4) ms → 클럭 틱 변환
LPIT0->TMR[0].TVAL  = timeout;                      // 5) 채널0 카운트 시작값
LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;    // 6) 채널0 시작 (T_EN=bit0)
```

1. **PCS와 CGC를 두 줄로 나누는 이유:** PCS는 CGC=0(꺼진 상태)일 때만 바꿀 수 있습니다. 첫 줄은 `=`로 CGC를 0으로 만들며 PCS를 쓰고, 둘째 줄이 `|=`로 CGC를 켭니다.
2. **40000의 의미:** 40MHz에서 1ms = 40,000클럭이므로 `delay(ms) × 40000`입니다. 32비트 한계 때문에 최대 약 107초(2³²÷40000)까지 가능합니다.
3. **LPIT 구조:** 채널 0은 TVAL부터 0까지 **감소**하는 다운카운터입니다. 0이 되면 `MSR`의 TIF0 플래그가 1이 되고 다시 TVAL로 재로드(주기 모드)됩니다.
4. 주석의 CHAIN=0, MODE=0, TSOI=0 등은 모두 TCTRL의 기본값이며, 별도 설정 없이 "32비트 주기 카운터"로 동작합니다.

## 4. delay_ms(volatile int ms): 블로킹 지연

```c
LPIT0_init(ms);                                          // 타이머 설정 + 시작
while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0)           // TIF0 플래그가 1이 될 때까지 폴링
    lpit0_ch0_flag_counter++;                            // ← while의 본문 (아래 주의)
LPIT0->MSR |= LPIT_MSR_TIF0_MASK;                        // 플래그 클리어
```

- **동작:** 타이머를 시작하고, 인터럽트 없이 폴링으로 타임아웃 플래그만 기다립니다. 그동안 CPU는 다른 일을 못 합니다(블로킹). 이게 녹취록에서 말한 "딜레이 때문에 버튼을 눌러도 바로 반영 안 되는" 원인입니다.
- **플래그 클리어는 `|=`로 1을 씁니다.** MSR의 TIF는 W1C(Write-1-to-Clear)라서 **1을 써야 지워집니다.** 0을 쓰면 안 지워집니다.
- **본문 주의:** while 뒤에 중괄호가 없으므로 `lpit0_ch0_flag_counter++`가 **대기 루프 본문**입니다. 대기하는 동안 계속 증가하는 값이라 의미 있는 카운터는 아닙니다. 시험에서 "이 변수 값은?"을 물으면 **의미 없는 값**이 정답입니다.
- `volatile int ms`는 인자 값이 컴파일러 최적화로 사라지지 않게 하는 용도입니다.

**한계(알아두면 좋은 점):** 타이머를 매번 재설정하지만 끄지는 않습니다. ms 값이 이전 호출과 다르면 첫 호출의 지연이 어긋날 수 있습니다. 새 TVAL은 현재 카운트가 끝난 뒤에 적용되기 때문입니다. ex3-p2는 100/500ms가 상태 변화 때만 바뀌어서 눈에 띄지 않습니다.

## 5. 시험 대비 체크리스트

week6 템플릿(`실습1_FND_94출력.txt`)에는 `0x11`, `0x01`, `0x00`처럼 값이 일부러 틀리거나 비워진 부분이 있습니다. 이런 빈칸 채우기 형태로 나올 가능성이 큽니다.

| 항목 | 정답/값 |
|---|---|
| SOSC / SPLL 출력 | 8MHz / 160MHz |
| LPIT PCS 값 | 6 (SPLLDIV2, 40MHz) |
| 1ms 틱 수 | 40000 |
| 플래그 마스크 | TIF0 = `0x01`, T_EN = `0x01` |
| 플래그 클리어 | `LPIT0->MSR \|= LPIT_MSR_TIF0_MASK;` (1을 씀) |
| 워치독 언락키 / CS 값 | `0xD928C520` / `0x2100` |
| 클럭 전환 확인 | `SCS == 6`이 될 때까지 대기 |
| RCCR 분주 | 값+1로 나눔 (코어 80, 버스 40) |
| 초기화 순서 | WDOG → SOSC → SPLL → NormalRUN → PORT → delay 사용 |

원하면 이 내용으로 빈칸 채우기 연습문제나 "이 코드의 버그 찾기" 모의문제를 만들어 드릴 수 있습니다.