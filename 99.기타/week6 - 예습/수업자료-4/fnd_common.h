#ifndef FND_COMMON_H
#define FND_COMMON_H

#include "device_registers.h"
#include "clocks_and_modes.h"
#include <stdint.h>

#define FND_SEGMENT_MASK      (0x7Fu << 1)
#define FND_DIGIT_2_MASK      ((1u << 10) | (1u << 11))
#define FND_DIGIT_4_MASK      ((1u << 10) | (1u << 11) | \
                               (1u << 12) | (1u << 13))
#define FND_BUTTON_PIN        12u
#define FND_BUTTON_MASK       (1u << FND_BUTTON_PIN)

static void FND_system_init(void)
{
    SOSC_init_8MHz();
    SPLL_init_160MHz();
    NormalRUNmode_80MHz();
}

static void FND_gpio_init(uint32_t digit_mask, uint8_t button_enabled)
{
    uint32_t pin;

    PCC->PCCn[PCC_PORTD_INDEX] = PCC_PCCn_CGC_MASK;
    PTD->PDDR |= FND_SEGMENT_MASK | digit_mask;
    PTD->PCOR = FND_SEGMENT_MASK | digit_mask;

    for (pin = 1u; pin <= 7u; ++pin) {
        PORTD->PCR[pin] = PORT_PCR_MUX(1);
    }
    for (pin = 10u; pin <= 13u; ++pin) {
        if ((digit_mask & (1u << pin)) != 0u) {
            PORTD->PCR[pin] = PORT_PCR_MUX(1);
        }
    }

    if (button_enabled != 0u) {
        PCC->PCCn[PCC_PORTC_INDEX] = PCC_PCCn_CGC_MASK;
        PTC->PDDR &= ~FND_BUTTON_MASK;
        PORTC->PCR[FND_BUTTON_PIN] = PORT_PCR_MUX(1) |
                                     PORT_PCR_PE_MASK |
                                     PORT_PCR_PS_MASK;
    }
}

static void FND_lpit_init(void)
{
    PCC->PCCn[PCC_LPIT_INDEX] = PCC_PCCn_PCS(6) |
                                PCC_PCCn_CGC_MASK;
    LPIT0->MCR |= LPIT_MCR_M_CEN_MASK;
    LPIT0->TMR[0].TCTRL = 0u;
    LPIT0->MSR = LPIT_MSR_TIF0_MASK;
}

static void FND_delay_ms(uint32_t milliseconds)
{
    LPIT0->TMR[0].TCTRL = 0u;
    LPIT0->MSR = LPIT_MSR_TIF0_MASK;
    LPIT0->TMR[0].TVAL = milliseconds * 40000u;
    LPIT0->TMR[0].TCTRL = LPIT_TMR_TCTRL_T_EN_MASK;

    while ((LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0u) {
    }

    LPIT0->TMR[0].TCTRL = 0u;
    LPIT0->MSR = LPIT_MSR_TIF0_MASK;
}

static uint32_t FND_segments(uint8_t digit)
{
    static const uint8_t patterns[10] = {
        0x3Fu, 0x06u, 0x5Bu, 0x4Fu, 0x66u,
        0x6Du, 0x7Du, 0x07u, 0x7Fu, 0x6Fu
    };

    if (digit > 9u) {
        return 0u;
    }
    return ((uint32_t)patterns[digit] << 1);
}

static void FND_scan_digits(const uint8_t *digits,
                            uint8_t digit_count,
                            uint32_t digit_mask)
{
    static const uint8_t digit_pins[4] = {10u, 11u, 12u, 13u};
    uint8_t index;

    for (index = 0u; index < digit_count; ++index) {
        uint32_t select_pin = 1u << digit_pins[index];

        PTD->PCOR = digit_mask;
        PTD->PCOR = FND_SEGMENT_MASK;
        PTD->PSOR = FND_segments(digits[index]);
        PTD->PSOR = select_pin;
        FND_delay_ms(2u);
        PTD->PCOR = select_pin;
    }
}

static void FND_show_2digits(uint8_t number)
{
    uint8_t digits[2];

    digits[0] = (uint8_t)((number / 10u) % 10u);
    digits[1] = (uint8_t)(number % 10u);
    FND_scan_digits(digits, 2u, FND_DIGIT_2_MASK);
}

static void FND_show_4digits(uint16_t number)
{
    uint8_t digits[4];

    number %= 10000u;
    digits[0] = (uint8_t)(number / 1000u);
    digits[1] = (uint8_t)((number / 100u) % 10u);
    digits[2] = (uint8_t)((number / 10u) % 10u);
    digits[3] = (uint8_t)(number % 10u);
    FND_scan_digits(digits, 4u, FND_DIGIT_4_MASK);
}

static uint8_t FND_button_is_on(void)
{
    return ((PTC->PDIR & FND_BUTTON_MASK) == 0u);
}

#endif
