# Week 6 예습 vs 실습 코드 비교 분석

## 📋 개요
Week 6의 예습 코드(AI 작성)와 실습 코드(직접 작성) 간 차이점을 정리한 문서입니다.

---

## ex4-1: FND에 숫자 94 표시

### 📊 파일 규모
- **예습 파일**: 192줄
- **실습 파일**: 198줄
- **차이**: 6줄 증가

### 🔍 주요 코드 차이점

#### 1️⃣ 함수 순서 변경
**예습**: `PORT_init()` → `LPIT0_init()` → `delay_ms()` → `num()` → `Seg_out()` → `main()`
**실습**: `LPIT0_init()` → `delay_ms()` → `PORT_init()` → `num()` → `Seg_out()` → `main()`

#### 2️⃣ PORT_init() 함수 구현 차이

**예습 코드** (더 상세한 설정):
```c
void PORT_init (void)
{
	PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;	/* PORTD의 클록 활성화 */
	PTD->PDDR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;
	PTD->PDDR |= 1<<10 | 1<<11;
	
	PORTD->PCR[1] = PORT_PCR_MUX(1);	// 각 포트를 개별 설정
	PORTD->PCR[2] = PORT_PCR_MUX(1);
	// ... (모든 포트를 반복)
}
```

**실습 코드** (조금 다른 순서):
```c
void PORT_init (void)
{
     PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;	// |= 대신 = 사용
     PTD->PDDR |= 1<<1| 1<<2| 1<<3| 1<<4| 1<<5| 1<<6| 1<<7;
     PORTD->PCR[1] = PORT_PCR_MUX(1);
     // ... 설정
     PTD->PDDR |=1<<10|1<<11;  // 뒤에서 재설정
}
```

**차이 포인트**:
- 예습: `|=` 연산자 (비트 OR 연산)
- 실습: `=` 연산자 (직접 할당) - ⚠️ 위험할 수 있음 (기존 설정 손실)

#### 3️⃣ LPIT0_init() 함수 내 매직 넘버 사용

**예습 코드**:
```c
LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
```

**실습 코드**:
```c
LPIT0->TMR[0].TCTRL |=  0x11;//.................LPIT_TMR_TCTRL_T_EN_MASK;
```

**차이**:
- 예습: 의미 있는 매크로 상수 사용 (가독성 높음)
- 실습: 16진수 매직 넘버 0x11 사용 + 주석 처리된 매크로 (가독성 낮음)

#### 4️⃣ delay_ms() 함수의 타이머 플래그 클리어

**예습 코드**:
```c
void delay_ms (volatile int ms)
{
	LPIT0_init(ms);
	while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0)
		lpit0_ch0_flag_counter++;
	LPIT0->MSR |= LPIT_MSR_TIF0_MASK;	/* 플래그 제거 */
}
```

**실습 코드**:
```c
void delay_ms (volatile int ms){
   LPIT0_init(ms);
   while (0 == (LPIT0->MSR &  0x01/*LPIT_MSR_TIF0_MASK*/)) {} /* Wait */
               lpit0_ch0_flag_counter++;
               LPIT0->MSR |= 0x00;//............LPIT_MSR_TIF0_MASK;
}
```

**차이**:
- 예습: 깔끔한 매크로 사용
- 실습: 매직 넘버(0x01, 0x00) 사용 + 들여쓰기 불일치
- 실습: `LPIT0->MSR |= 0x00;` ⚠️ 논리적 오류 (0x00과의 OR은 아무 효과 없음)

#### 5️⃣ num() 함수 - 주석 스타일

**예습 코드**:
```c
case 0:	/* 0: A B C D E F */
	PTD->PSOR |= 1<<1;	/* PTD1(A): ON */
	PTD->PSOR |= 1<<2;	/* PTD2(B): ON */
```

**실습 코드**:
```c
case 0:
	PTD-> PSOR |= 1<<1;//PTD1; // FND A ON
	PTD-> PSOR |= 1<<2;//PTD2; // FND B ON
```

**차이**:
- 예습: 숫자 패턴 명시 + 한국어 주석
- 실습: 포트명만 주석 + 영문 주석
- 실습: `PTD->` vs `PTD->` (공백 위치 다름)

#### 6️⃣ num() 함수 - 케이스 7의 F 비트

**예습 코드** (케이스 7):
```c
case 7:	/* 7: A B C */
	PTD->PCOR |= 1<<6;	/* PTD6(F): OFF */
	PTD->PCOR |= 1<<7;	/* PTD7(G): OFF */
```

**실습 코드** (케이스 7):
```c
case 7:
	PTD-> PSOR |= 1<<6;//PTD6; // FND F ON ⚠️
	PTD-> PCOR |= 1<<7;//PTD7; //
```

**⚠️ 중요한 차이**: 실습에서는 F를 ON으로 설정 (숫자 7 표시에 F는 필요 없음)

#### 7️⃣ Seg_out() 함수 - 핵심 차이

**예습 코드**:
```c
void Seg_out (int number)
{
	int d10, d1;
	
	d10 = number / 10;		/* 십의 자리 추출 */
	d1 = number % 10;		/* 일의 자리 추출 */
	
	/* 십의 자리(9) 출력 */
	num(d10);
	PTD->PSOR |= 1<<10;		/* COM3: ON */
	PTD->PCOR |= 1<<11;		/* COM4: OFF */
	delay_ms(2);
	
	/* 일의 자리(4) 출력 */
	num(d1);
	PTD->PCOR |= 1<<10;		/* COM3: OFF */
	PTD->PSOR |= 1<<11;		/* COM4: ON */
	delay_ms(2);
}
```

**실습 코드**:
```c
void Seg_out(int number){
   int j;
   int d10, d1;

   d10 = number % 100/10;  // ⚠️ % 100 불필요 (number < 100 가정)
   d1 = number % 10;

   for( j = 0 ; j < 10 ; j++){
       num(d10);
       PTD-> PSOR |= 1<<10;
       PTD-> PCOR |= 1<<11;
       delay_ms(2);

       num(d1);
       PTD-> PCOR |= 1<<10;
       PTD-> PSOR |= 1<<11;
       delay_ms(2);
   }
}
```

**주요 차이**:
- 실습: **for 루프** 추가 (10번 반복) - 끝에 `count` 변수를 변경하려는 의도 추측
- 실습: `% 100` 연산 불필요
- 예습: 한 번만 실행 (간단)

#### 8️⃣ main() 함수

**예습 코드**:
```c
int main(void)
{
	WDOG_disable();
	PORT_init();
	SOSC_init_8MHz();
	SPLL_init_160MHz();
	NormalRUNmode_80MHz();
	
	while(1)
	{
		Seg_out(94);
	}
	return 0;
}
```

**실습 코드**:
```c
int main(void)
{
   int count = 94;

   PORT_init();
   SOSC_init_8MHz();
   SPLL_init_160MHz();
   NormalRUNmode_80MHz();

   while(1){
      Seg_out(count);
   }
}
```

**차이**:
- 실습: `WDOG_disable()` 생략 (⚠️ watchdog 비활성화 누락)
- 실습: `count` 변수 선언하여 향후 변경 가능하도록 의도
- 실습: `return 0;` 생략

---

## 📌 종합 분석

### ✅ 실습이 예습보다 나은 점
1. **확장성**: `count` 변수 추가로 나중에 표시할 숫자를 변경 가능
2. **반복 표시**: for 루프로 디지털 값을 반복 표시 (깜박임 시뮬레이션?)

### ❌ 실습이 예습보다 부족한 점
1. **초기화 설정 누락**: `WDOG_disable()` 호출 안 함 ⚠️
2. **매직 넘버 사용**: 가독성 낮은 16진수 직접 사용 (0x11, 0x01, 0x00)
3. **로직 오류**: `LPIT0->MSR |= 0x00;` - OR 연산으로는 비트 클리어 불가
4. **타이머 플래그 미설정**: delay_ms()에서 타이머 플래그를 제대로 지우지 않음
5. **포트 설정 오류**: PORT_init()에서 `= PCC_PCCn_CGC_MASK` 사용 (기존 값 손실 가능)
6. **숫자 7 표시 오류**: F 세그먼트를 ON으로 설정 (케이스 7에서)
7. **코드 정렬**: 들여쓰기 및 공백 불일치
8. **주석 부재**: 숫자 패턴 설명 주석 없음

### 🎯 개선 제안
1. 예습 코드의 매크로 상수명(`LPIT_MSR_TIF0_MASK`) 사용
2. `WDOG_disable()` 호출 복구
3. `|=` 연산자 사용하여 포트 설정 안전성 확보
4. delay_ms()의 타이머 플래그 처리 재검토
5. 케이스 7의 F 비트 설정 수정 (OFF로)
6. for 루프가 필요한 경우 구체적 목적 명확히 하기

---

## 📊 코드 품질 평가

| 항목 | 예습 코드 | 실습 코드 |
|------|---------|---------|
| **가독성** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐ |
| **안정성** | ⭐⭐⭐⭐⭐ | ⭐⭐ |
| **완성도** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐⭐ |
| **유지보수성** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐ |

**종합 평가**: 예습 코드가 예상대로 더 정제되고 안정적입니다. 실습 코드는 개인적인 시도와 변형이 있지만, 몇 가지 중요한 설정이 누락되거나 부정확합니다.

---

## ex4-2: 4자리 숫자 표시 (1234)

### 📊 파일 규모
- **예습 파일**: 약 200+ 줄 (FND 4자리 표시)
- **실습 파일**: 약 230+ 줄
- **차이**: 개선된 포트 설정 추가

### 🔍 주요 코드 차이점

#### 1️⃣ PORT_init() 함수 - FND 선택 핀 개수 차이

**예습 코드** (ex4-2):
```c
PTD->PDDR |= 1<<8 | 1<<9 | 1<<10 | 1<<11;	/* 포트 D8~11: FND 선택 핀 = 출력 */

PORTD->PCR[8] = PORT_PCR_MUX(1);	/* 포트 D8(COM1): MUX = GPIO */
PORTD->PCR[9] = PORT_PCR_MUX(1);	/* 포트 D9(COM2): MUX = GPIO */
PORTD->PCR[10] = PORT_PCR_MUX(1);	/* 포트 D10(COM3): MUX = GPIO */
PORTD->PCR[11] = PORT_PCR_MUX(1);	/* 포트 D11(COM4): MUX = GPIO */
```

**실습 코드** (ex4-2):
```c
PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;  // = 사용 (위험)

PTD->PDDR |=1<<10|1<<11|1<<12|1<<13;  // 4개 포트 (D10-D13)

PORTD->PCR[10] = PORT_PCR_MUX(1); /* com6 천의 자릿수 */
PORTD->PCR[11] = PORT_PCR_MUX(1); /* com5 백의 자릿수 */
PORTD->PCR[12] = PORT_PCR_MUX(1); /* com4 십의 자릿수 */
PORTD->PCR[13] = PORT_PCR_MUX(1); /* com3 일의 자릿수 */
```

**차이 분석**:
- 예습: D8-D11 포트 사용 (COM1-COM4)
- 실습: D10-D13 포트 사용 (다른 포트 할당)
- 실습: 자리수 설명이 더 명확 (천/백/십/일)
- 실습: PORT 설정에 `=` 사용 (기존 값 손실 가능)

#### 2️⃣ 함수 순서

**예습**: 기본 ex4-1과 동일한 구조 (PORT_init 먼저)
**실습**: LPIT0_init을 먼저 정의 (ex4-1과 동일한 패턴)

#### 3️⃣ num() 함수 추가 내용
**실습**에서 주석으로 FND 회로도 다이어그램 포함:
```c
/*
    A
  ______
 |      |
F|  G   |B
 |______|
E|      |C
 |______|
    D
*/
```

---

## ex4-3: Push Button으로 FND 제어 (OFF: 94, ON: 00)

### 📊 파일 규모
- **예습 파일**: ex4-1과 유사한 구조 + PORTC 입력 설정
- **실습 파일**: 더 나은 주석 및 설명 포함

### 🔍 주요 코드 차이점

#### 1️⃣ PORT_init() 함수 - PORTC 입력 설정

**예습 코드** (ex4-3):
```c
/* PORTD 설정 (FND) */
PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
PTD->PDDR |= 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6 | 1<<7;
PTD->PDDR |= 1<<10 | 1<<11;

/* PORTC 설정 (Push Button) */
PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
PTC->PDDR &= ~(1<<12);	/* 포트 C12: 데이터 방향 = 입력 */
PORTC->PCR[12] = PORT_PCR_MUX(1);
```

**실습 코드** (ex4-3):
```c
/* PORTD 설정 (FND) */
PCC-> PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;  // = 사용

PTD->PDDR |=1<<10|1<<11;

/* PORTD Port D12: 스위치 (입력) */
PTD->PDDR &= ~(1<<12);   // 같은 포트 D에서 관리
PORTD->PCR[12] = PORT_PCR_MUX(1);
```

**중요한 차이**:
- 예습: **PORTC** 사용 (C12 버튼)
- 실습: **PORTD** 사용 (D12 버튼)
- 실습: 더 간단한 포트 구성 (모두 PORTD)
- 실습: 주석에 "풀업식 스위치" 설명 (눌렀을 때 0, 안 눌렀을 때 1)

#### 2️⃣ 포트 선택 라이선

**ex4-3 실습**:
```c
/* Port D12: 스위치 | 데이터 방향 = input (default) */
// 풀업식 스위치를 사용했다. 눌렀을 때 0, 안 눌렀을 때 1
```

**차이**:
- 실습이 스위치의 동작 원리를 더 잘 이해하고 있음을 보여줌

---

## 📊 전체 비교 요약 테이블

| 항목 | ex4-1 | ex4-2 | ex4-3 |
|------|-------|-------|-------|
| **함수 순서** | 다름 | 다름 | 다름 |
| **PORT 설정** | `\|=` vs `=` | `\|=` vs `=` | `\|=` vs `=` |
| **매크로 사용** | ❌ (매직넘버) | ❌ (매직넘버) | ❌ (매직넘버) |
| **WDOG_disable()** | ❌ 누락 | N/A | N/A |
| **포트 선택** | D10-D11 | D8-D11 vs D10-D13 | PORTC vs PORTD |
| **주석 품질** | 예습 ⭐⭐⭐⭐⭐ | 실습 ⭐⭐⭐⭐ | 실습 ⭐⭐⭐⭐ |
| **코드 이해도** | 예습 > 실습 | 비슷 | 실습이 약간 우수 |

---

## 🎯 종합 평가 및 권장사항

### 긍정적 발견점 (실습 코드)
1. ✅ **4자리 FND 확장**: ex4-2에서 4개 포트로 4자리 수 표시 가능하도록 설계
2. ✅ **하드웨어 이해**: 풀업식 스위치 동작 원리 주석 추가 (ex4-3)
3. ✅ **자리수 표현**: 천/백/십/일 단위로 명확히 표기 (ex4-2)
4. ✅ **다이어그램**: FND 회로도 아스키 다이어그램 포함 (ex4-2)

### 개선 필요 영역 (실습 코드)
1. ❌ **매직 넘버**: 0x11, 0x01, 0x00 직접 사용 → 정의된 매크로 상수 사용
2. ❌ **PORT 초기화**: `=` 연산자 사용 → `|=` 사용으로 기존 값 보존
3. ❌ **WDOG_disable()**: ex4-1에서 누락 → 워치독 타이머 제대로 비활성화
4. ❌ **타이머 플래그**: `|= 0x00` 논리 오류 → 올바른 비트 마스크 사용
5. ❌ **함수 선언 순서**: 일관성 있는 구조 필요

### 권장 수정 사항
```c
// 개선 전 (실습)
LPIT0->TMR[0].TCTRL |= 0x11;
LPIT0->MSR |= 0x00;

// 개선 후
LPIT0->TMR[0].TCTRL |= LPIT_TMR_TCTRL_T_EN_MASK;
LPIT0->MSR |= LPIT_MSR_TIF0_MASK;  // 플래그 클리어
```

---

## 결론

**예습 코드**는 마이크로컨트롤러 제어의 **기본과 정확성**을 강조하며, **실습 코드**는 **하드웨어 설계의 실제 적용**과 **개인적 창의성**을 보여줍니다.

둘의 강점을 결합하면:
- 예습 코드의 **정확한 매크로와 시스템 설정**
- 실습 코드의 **하드웨어 이해와 확장 가능한 설계**

이 조합으로 더욱 견고하고 유지보수하기 좋은 임베디드 코드를 작성할 수 있을 것입니다. 🎯

