/*
 * common.c - 공통 함수 구현 파일
 * 
 * 모든 모드에서 사용하는 공통 함수들을 구현합니다:
 * - 센서 읽기 함수 (CdS, 가변저항)
 * - ADC-PWM 변환 함수 (선형, 역함수)
 * - PWM 출력 제어 함수
 * - 7-SEGMENT LED 제어 함수 (프레임워크)
 * - 타이머 제어 함수
 */

#include "common.h"

/* ==================== ADC-PWM 변환 함수 ==================== */

/*
 * ADC 값을 PWM 듀티로 선형 변환 (정방향)
 * 
 * 목적:
 *   가변저항에서 읽은 ADC 값을 그대로 LED 밝기로 변환
 *   가변저항 값 ↑ → LED 밝기 ↑
 * 
 * 입력:  adc_val (0-4095, 12비트 ADC 범위)
 * 출력:  duty (0-7999, PWM 듀티 범위)
 * 
 * 공식:
 *   duty = (adc_val / 4095) × 7999
 *   
 * 예시:
 *   adc_val = 0    → duty = 0      (LED OFF)
 *   adc_val = 2048 → duty ≈ 3999   (50% 밝기)
 *   adc_val = 4095 → duty = 7999   (100% 밝기)
 */
int adc_to_pwm_duty(uint16_t adc_val)
{
    /* 1. 범위 체크: ADC 값이 최대값을 넘으면 클리핑 */
    if (adc_val > 4095)
        adc_val = 4095;
    
    /* 2. 선형 변환: ADC 범위(0-4095)를 PWM 범위(0-7999)로 매핑 */
    /* 계산: (adc_val × 7999) / 4095
     * 
     * 왜 이 공식인가?
     * - ADC가 4095일 때 PWM이 7999가 되어야 함
     * - ADC = 0일 때 PWM = 0
     * - 중간값이 비례하게 매핑됨 (선형성)
     */
    int duty = (int)((adc_val * PWM_DUTY_MAX) / 4095);
    
    /* 3. 반환 */
    return duty;
}

/*
 * ADC 값을 PWM 듀티로 역함수 변환
 * 
 * 목적:
 *   CdS 센서에서 읽은 ADC 값을 "역으로" LED 밝기로 변환
 *   주변이 밝음 → LED 어두워짐
 *   주변이 어두움 → LED 밝아짐
 * 
 * 입력:  adc_val (0-4095, CdS 센서 값)
 * 출력:  duty (0-7999, PWM 듀티)
 * 
 * 공식:
 *   duty = PWM_DUTY_MAX - (adc_val / 4095) × PWM_DUTY_MAX
 *       = 7999 - (adc_val × 7999 / 4095)
 * 
 * 예시:
 *   adc_val = 0    → duty = 7999   (밤, LED 밝음)
 *   adc_val = 2048 → duty ≈ 4000   (반 정도 밝음, LED 중간)
 *   adc_val = 4095 → duty = 0      (낮, LED OFF)
 * 
 * 센서 특성 (손전등 조도 조절):
 *   손전등 없음        → 어두움      → ADC 낮음  → LED 밝음
 *   손전등 약하게       → 중간        → ADC 중간  → LED 중간
 *   손전등 강하게       → 밝음        → ADC 높음  → LED 어두움
 */
int adc_inverse_pwm(uint16_t adc_val)
{
    /* 1. 범위 체크 */
    if (adc_val > 4095)
        adc_val = 4095;
    
    /* 2. 먼저 선형 변환하여 0-7999 범위의 값 얻기 */
    int linear_duty = adc_to_pwm_duty(adc_val);
    
    /* 3. 역함수: 7999에서 선형값을 뺀다 (반대로 변환) */
    /* 
     * 역변환 로직:
     * - linear_duty = 0일 때 역 = 7999 (밝음)
     * - linear_duty = 7999일 때 역 = 0 (어둠)
     * 
     * 계산:
     * inverse_duty = PWM_DUTY_MAX - linear_duty
     *              = 7999 - linear_duty
     */
    int inverse_duty = PWM_DUTY_MAX - linear_duty;
    
    /* 4. 반환 */
    return inverse_duty;
}

/* ==================== 센서 읽기 함수 ==================== */

/*
 * CdS 조도 센서 값 읽기
 * 
 * 목적:
 *   주변 밝기를 감지하여 ADC 값으로 반환
 * 
 * 센서 연결:
 *   물리적 핀: PORTC 15번
 *   ADC 채널: ADC0_SE13
 * 
 * 반환값:
 *   0-4095 (12비트 ADC 범위)
 *   - 0에 가까움 = 어두움 (밤)
 *   - 4095에 가까움 = 밝음 (낮)
 * 
 * 프로세스:
 *   1. ADC 채널 13 선택
 *   2. ADC 변환 시작 및 완료 대기
 *   3. 변환된 값 읽기 및 반환
 */
uint16_t read_cds_sensor(void)
{
    /* 1. ADC 채널 13 선택 (CdS 센서가 연결된 채널) */
    convertAdcChan(ADC_CDS_CHANNEL);
    
    /* 2. ADC 변환 완료 대기
     * adc_complete()가 1을 반환할 때까지 대기
     * (변환이 완료되면 1을 반환)
     */
    while (adc_complete() == 0) {
        /* 대기 중... ADC 변환 중 */
    }
    
    /* 3. 변환된 값 읽기 및 반환 */
    uint16_t adc_result = read_adc_chx();
    
    return adc_result;
}

/*
 * 가변저항 값 읽기 (모드 1: 수동 모드에서 사용)
 * 
 * 목적:
 *   사용자가 조정한 가변저항의 위치를 ADC 값으로 읽기
 * 
 * 센서 연결:
 *   물리적 핀: PORTC 14번
 *   ADC 채널: ADC0_SE12
 * 
 * 반환값:
 *   0-4095 (12비트 ADC 범위)
 *   - 0에 가까움 = 가변저항 한쪽 끝 (LED OFF)
 *   - 4095에 가까움 = 가변저항 다른 쪽 끝 (LED 최대 밝기)
 * 
 * 프로세스:
 *   1. ADC 채널 12 선택
 *   2. ADC 변환 시작 및 완료 대기
 *   3. 변환된 값 읽기 및 반환
 */
uint16_t read_pot_sensor(void)
{
    /* 1. ADC 채널 12 선택 (가변저항이 연결된 채널) */
    convertAdcChan(ADC_POT_CHANNEL);
    
    /* 2. ADC 변환 완료 대기 */
    while (adc_complete() == 0) {
        /* 대기 중... ADC 변환 중 */
    }
    
    /* 3. 변환된 값 읽기 및 반환 */
    uint16_t adc_result = read_adc_chx();
    
    return adc_result;
}

/* ==================== PWM 출력 제어 함수 ==================== */

/*
 * PWM 듀티사이클 설정 함수
 * 
 * 목적:
 *   LED의 밝기를 제어 (0: OFF ~ 7999: 최대 밝기)
 * 
 * 하드웨어:
 *   - 모듈: FTM0 (Flexible Timer Module 0)
 *   - 채널: CH1
 *   - 핀: PTD16 (PORTD 16번)
 *   - 주기: 1ms (1kHz)
 * 
 * 듀티사이클 설명:
 *   - duty = 0     → 0% 듀티   → LED OFF (항상 OFF)
 *   - duty = 4000  → 50% 듀티  → LED 중간 밝기
 *   - duty = 7999  → 100% 듀티 → LED 최대 밝기 (항상 ON)
 * 
 * 함수 호출 예시:
 *   FTM0_CH1_PWM(0);     // LED 끄기
 *   FTM0_CH1_PWM(4000);  // LED 50% 밝기
 *   FTM0_CH1_PWM(7999);  // LED 100% 밝기
 */
void FTM0_CH1_PWM(int duty)
{
    /* 1. 범위 체크: duty 값을 0-7999 범위로 클리핑 */
    if (duty < 0)
        duty = 0;
    if (duty > PWM_DUTY_MAX)
        duty = PWM_DUTY_MAX;
    
    /* 2. FTM0 채널 1의 비교값(CnV) 설정
     * 
     * PWM 작동 원리:
     * - 카운터가 0부터 MOD(8000)까지 증가
     * - CnV 값까지는 출력이 HIGH
     * - CnV 값 이후는 출력이 LOW
     * 
     * 예시:
     * CnV = 0     → 항상 LOW  → LED OFF
     * CnV = 4000  → 50% 시간 HIGH → 50% 밝기
     * CnV = 7999  → 거의 항상 HIGH → 최대 밝기
     */
    FTM0->CONTROLS[1].CnV = duty;
    
    /* 3. FTM0 카운터 시작 (클록 소스 활성화)
     * 클록 소스 선택: 3 = external clock (외부 클록)
     * 
     * 주의: 처음 호출 시 카운터가 시작되고,
     *       이후 호출에서는 CnV만 업데이트됨
     */
    FTM0->SC |= FTM_SC_CLKS(3);
}

/* ==================== 7-SEGMENT LED 제어 함수 ==================== */

/*
 * 7-SEGMENT LED로 모드 번호 표시
 * 
 * 목적:
 *   현재 동작 모드를 7-SEGMENT LED에 숫자로 표시
 *   모드 0, 1, 2, 3을 한 자리 숫자로 표시
 * 
 * 입력:
 *   mode (0-3): 표시할 모드 번호
 *   - 0 → "0" 표시
 *   - 1 → "1" 표시
 *   - 2 → "2" 표시
 *   - 3 → "3" 표시
 * 
 * 프레임워크:
 *   이 함수는 현재 프레임워크 상태입니다.
 *   7-SEGMENT LED가 연결되면 아래의 TODO 부분을 구현하세요.
 */
void display_mode(uint8_t mode)
{
    /* 범위 체크 */
    if (mode > 3)
        mode = 0;
    
    /* TODO: 7-SEGMENT LED 핀 연결 정보에 따라 구현
     * 
     * 예상되는 구현 로직:
     * 
     * 7-SEGMENT LED 세그먼트 배열 (a-f):
     *   ___a___
     *  |       |
     *  f       b
     *  |___g___|
     *  |       |
     *  e       c
     *  |___d___|
     * 
     * 각 숫자별 세그먼트 조합:
     * "0": a, b, c, d, e, f (g 제외)
     * "1": b, c
     * "2": a, b, g, e, d
     * "3": a, b, g, c, d
     * 
     * GPIO를 통해 각 세그먼트를 HIGH/LOW로 제어
     * 
     * 예시 코드 (보드 연결 필요):
     *   PORT_t *port = PORTB;  // 사용할 포트
     *   if (mode == 0) {
     *       port->PCR[0] = 1;  // segment a ON
     *       port->PCR[1] = 1;  // segment b ON
     *       // ... 다른 세그먼트 설정
     *   }
     */
    
    /* 현재 상태: LED 제어 하드웨어가 미정의 상태
     * 사용 포트와 핀 번호가 필요합니다.
     */
}

/*
 * 7-SEGMENT LED로 남은 시간 표시 (타이머 모드)
 * 
 * 목적:
 *   타이머 모드에서 남은 시간을 7-SEGMENT LED에 표시
 *   분 단위 또는 "MM:SS" 형식으로 표시
 * 
 * 입력:
 *   seconds: 남은 시간 (초 단위)
 *   - 300 → "5분" 또는 "05:00" 표시
 *   - 59 → "59초" 또는 "00:59" 표시
 *   - 0 → "00:00" 표시
 * 
 * 주의사항:
 *   - 2개 디지트만 가능하면 분 단위만 표시 가능
 *   - 4개 디지트 가능하면 "MM:SS" 형식 표시 가능
 *   - 보드의 7-SEGMENT LED 개수에 따라 달라짐
 */
void display_timer_countdown(uint32_t seconds)
{
    /* 시간 단위 변환 */
    uint32_t minutes = seconds / 60;
    uint32_t remaining_seconds = seconds % 60;
    
    /* TODO: 7-SEGMENT LED 표시 로직
     * 
     * 2개 디지트 사용 시:
     *   minutes를 두 자리 숫자로 표시
     *   예: 5분 → "05" 표시
     * 
     * 4개 디지트 사용 시:
     *   "MM:SS" 형식으로 표시
     *   예: 5분 30초 → "05:30" 표시
     */
}

/* ==================== 타이머 제어 함수 ==================== */

/* 외부 변수 선언 (mode_timer.c에서 정의) */
extern volatile uint32_t timer_remaining;
extern volatile uint8_t timer_expired;
extern volatile uint8_t timer_running;

/*
 * 타이머 시작 함수
 * 
 * 목적:
 *   지정된 시간만큼 카운트다운 시작
 * 
 * 입력:
 *   seconds: 카운트다운 시간 (초 단위)
 *   예: timer_start(300) → 5분 카운트다운 시작
 * 
 * 동작:
 *   1. 타이머 변수 초기화
 *   2. LPIT0 타이머 활성화
 *   3. 1초마다 timer_tick() 호출로 카운트다운
 */
void timer_start(uint32_t seconds)
{
    /* 1. 타이머 변수 초기화 */
    timer_remaining = seconds;
    timer_expired = 0;
    timer_running = 1;
    
    /* 2. 현재 모드의 기본 밝기로 LED 켜기 */
    FTM0_CH1_PWM(4000);  /* 50% 밝기로 설정 */
}

/*
 * 타이머 중지 함수
 * 
 * 목적:
 *   진행 중인 타이머 중지 및 LED 소등
 * 
 * 동작:
 *   1. 타이머 실행 플래그 해제
 *   2. 타이머 카운터 초기화
 *   3. LED 끄기
 */
void timer_stop(void)
{
    /* 1. 타이머 중지 */
    timer_running = 0;
    
    /* 2. 남은 시간 초기화 */
    timer_remaining = 0;
    
    /* 3. LED 끄기 */
    FTM0_CH1_PWM(0);
}

/*
 * 타이머 카운트다운 함수 (인터럽트 콜백)
 * 
 * 목적:
 *   LPIT0_Ch0_IRQHandler에서 1초마다 호출
 *   남은 시간을 1초씩 감소시킴
 * 
 * 호출 위치:
 *   main.c의 LPIT0_Ch0_IRQHandler() 함수 내에서
 *   매 1초마다 자동으로 호출됨
 * 
 * 동작:
 *   1. 타이머가 실행 중이고 남은 시간이 있으면 감소
 *   2. 남은 시간이 0이 되면 expired 플래그 설정
 *   3. 7-SEGMENT LED 업데이트 (구현 필요)
 */
void timer_tick(void)
{
    /* 1. 타이머 실행 중이고 남은 시간이 있는지 확인 */
    if (timer_running && timer_remaining > 0)
    {
        /* 2. 남은 시간 1초 감소 */
        timer_remaining--;
        
        /* 3. 7-SEGMENT LED로 남은 시간 표시 (선택사항) */
        // display_timer_countdown(timer_remaining);
        
        /* 4. 남은 시간이 0이 되면 expired 플래그 설정 */
        if (timer_remaining == 0)
        {
            timer_expired = 1;
            /* 여기서 타이머 종료 처리는 mode_timer.c의
             * do_mode_timer()에서 수행 */
        }
    }
}

/*
 * 남은 시간 조회 함수
 * 
 * 목적:
 *   현재 타이머의 남은 시간을 조회
 * 
 * 반환값:
 *   남은 시간 (초 단위)
 *   예: 300 (5분 남음)
 * 
 * 사용 예시:
 *   uint32_t remaining = timer_get_remaining();
 *   display_timer_countdown(remaining);  // 화면에 표시
 */
uint32_t timer_get_remaining(void)
{
    return timer_remaining;
}

/*
 * 타이머 실행 상태 조회 함수
 * 
 * 목적:
 *   타이머가 현재 실행 중인지 확인
 * 
 * 반환값:
 *   1 = 타이머 실행 중
 *   0 = 타이머 중지 상태
 * 
 * 사용 예시:
 *   if (timer_is_running()) {
 *       // 타이머가 실행 중이면 실행
 *   }
 */
uint8_t timer_is_running(void)
{
    return timer_running;
}

/*
 * 사용자정의 모드 밝기 설정 함수
 * 
 * 목적:
 *   모드 2 (사용자정의 모드)에서 고정 밝기를 조절
 * 
 * 입력:
 *   brightness: 밝기값 (0-7999)
 *   - 0 = LED OFF
 *   - 4000 = 50% 밝기
 *   - 7999 = 최대 밝기
 * 
 * 범위 체크:
 *   입력값이 범위를 벗어나면 자동으로 클리핑
 *   0 미만 → 0으로 설정
 *   7999 초과 → 7999로 설정
 */
void set_custom_brightness(int brightness)
{
    /* 1. 최소값 체크 */
    if (brightness < 0)
        brightness = 0;
    
    /* 2. 최대값 체크 */
    if (brightness > PWM_DUTY_MAX)
        brightness = PWM_DUTY_MAX;
    
    /* 3. PWM 적용 */
    FTM0_CH1_PWM(brightness);
}
