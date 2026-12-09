/*
 * 센서 입력 구현
 * CdS 조도 센서와 가변저항 ADC 입력 처리
 */

#include "sensor.h"
#include "ADC.h"

void sensor_init(void)
{
    /* ADC는 ADC_init()에서 이미 초기화됨 */
    /* 두 채널이 준비되어 있는지만 확인 */
}

uint16_t read_cds_sensor(void)
{
    /* CdS 센서를 ADC 채널 13에서 읽기 */
    convertAdcChan(CDS_SENSOR_CHANNEL);
    while (adc_complete() == 0) {}
    return read_adc_chx();
}

uint16_t read_potentiometer(void)
{
    /* 가변저항을 ADC 채널 12에서 읽기 */
    convertAdcChan(POTENTIOMETER_CHANNEL);
    while (adc_complete() == 0) {}
    return read_adc_chx();
}

uint8_t adc_to_brightness(uint16_t adc_value)
{
    /*
     * 12비트 ADC 값 (0-4095)을 밝기 (0-100)로 변환
     * 선형 매핑: 밝기 = (adc_value / 4095) * 100
     */
    if (adc_value > 4095)
        adc_value = 4095;
    
    return (uint8_t)((adc_value * 100) / 4095);
}

uint8_t cds_to_brightness(uint16_t cds_value)
{
    /*
     * CdS 센서: 어두울 때 저항 큼, 밝을 때 저항 작음
     * 밝을 때: ADC 값 큼 -> 밝기는 낮아야 함
     * 어두울 때: ADC 값 작음 -> 밝기는 높아야 함
     * 역함수 매핑: 밝기 = 100 - (cds_value / 4095) * 100
     */
    if (cds_value > 4095)
        cds_value = 4095;
    
    uint8_t brightness = 100 - adc_to_brightness(cds_value);
    return brightness;
}
