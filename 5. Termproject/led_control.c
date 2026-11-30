/*
 * LED PWM 제어 구현
 * TPM2 (타이머 PWM 모듈)를 사용한 밝기 제어
 */

#include "led_control.h"
#include "clocks_and_modes.h"

static uint8_t current_brightness = 50;  /* 기본값 50% 밝기 */

void LED_init(void)
{
    /* PORTC 클록 활성화 */
    PCC->PCCn[LED_PORT_INDEX] |= PCC_PCCn_CGC_MASK;
    
    /* PORTC0을 GPIO/PWM으로 설정 */
    LED_PORT->PCR[LED_PIN] = PORT_PCR_MUX(3);  /* MUX = 3: TPM2_CH0 대체 기능 */
    
    /* TPM2 클록 활성화 */
    PCC->PCCn[LED_PWM_MOD_INDEX] &= ~PCC_PCCn_CGC_MASK;
    PCC->PCCn[LED_PWM_MOD_INDEX] |= PCC_PCCn_PCS(6);  /* 클록 소스: SPLL2_DIV2_CLK */
    PCC->PCCn[LED_PWM_MOD_INDEX] |= PCC_PCCn_CGC_MASK;  /* 클록 활성화 */
    
    /* TPM2를 PWM으로 설정 */
    LED_PWM_MOD->SC = 0;  /* 설정 중에 타이머 비활성화 */
    
    /* PWM 주기 설정: 20ms (50Hz), 80MHz 클록, 프리스케일러 128
     * 주기 = MOD / (클록 / 프리스케일러) = MOD / (80MHz / 128) = MOD / 625kHz
     * 20ms에 대해: MOD = 625k * 0.02 = 12500 */
    LED_PWM_MOD->MOD = 12500;
    
    /* 채널 0을 PWM 엣지 정렬, 하이 트루 펄스로 설정 */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnSC = 0;
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnSC |= (TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK);
    
    /* 초기 듀티사이클 설정 (50%) */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnV = (12500 * current_brightness) / 100;
    
    /* TPM 설정: 프리스케일러 = 128, 업 카운팅, TPM 활성화 */
    LED_PWM_MOD->SC = TPM_SC_PS(7);  /* 프리스케일러 = 128 (2^7) */
    LED_PWM_MOD->SC |= TPM_SC_CMOD(1);  /* TPM 클록 활성화 */
}

void LED_set_brightness(uint8_t duty_cycle)
{
    if (duty_cycle > 100)
        duty_cycle = 100;
    
    current_brightness = duty_cycle;
    
    /* PWM 듀티사이클 업데이트 */
    LED_PWM_MOD->CONTROLS[LED_PWM_CHANNEL].CnV = (LED_PWM_MOD->MOD * duty_cycle) / 100;
}

void LED_on(void)
{
    LED_set_brightness(100);  /* 100% 밝기 */
}

void LED_off(void)
{
    LED_set_brightness(0);    /* 0% 밝기 */
}

uint8_t LED_get_brightness(void)
{
    return current_brightness;
}
