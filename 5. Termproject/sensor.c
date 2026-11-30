/*
 * Sensor Input Implementation
 * Handles CdS luminosity sensor and potentiometer ADC inputs
 */

#include "sensor.h"
#include "ADC.h"

void sensor_init(void)
{
    /* ADC already initialized in ADC_init() from clocks_and_modes */
    /* Just ensure both channels are ready */
}

uint16_t read_cds_sensor(void)
{
    /* Read CdS sensor from ADC channel 13 */
    convertAdcChan(CDS_SENSOR_CHANNEL);
    while (adc_complete() == 0) {}
    return read_adc_chx();
}

uint16_t read_potentiometer(void)
{
    /* Read potentiometer from ADC channel 12 */
    convertAdcChan(POTENTIOMETER_CHANNEL);
    while (adc_complete() == 0) {}
    return read_adc_chx();
}

uint8_t adc_to_brightness(uint16_t adc_value)
{
    /*
     * Convert 12-bit ADC value (0-4095) to brightness (0-100)
     * Linear mapping: brightness = (adc_value / 4095) * 100
     */
    if (adc_value > 4095)
        adc_value = 4095;
    
    return (uint8_t)((adc_value * 100) / 4095);
}

uint8_t cds_to_brightness(uint16_t cds_value)
{
    /*
     * CdS sensor: High resistance in darkness, low resistance in bright light
     * When bright: ADC value high -> brightness should be LOW
     * When dark: ADC value low -> brightness should be HIGH
     * Inverse mapping: brightness = 100 - (cds_value / 4095) * 100
     */
    if (cds_value > 4095)
        cds_value = 4095;
    
    uint8_t brightness = 100 - adc_to_brightness(cds_value);
    return brightness;
}
