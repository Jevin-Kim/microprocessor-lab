/*
 * 센서 입력 헤더
 * 목적: CdS 조도 센서와 가변저항 ADC 입력 처리
 */

#ifndef SENSOR_H_
#define SENSOR_H_

#include "device_registers.h"

/* ADC 채널 설정 */
#define CDS_SENSOR_CHANNEL     13   /* CdS 센서 ADC 채널 */
#define POTENTIOMETER_CHANNEL  12   /* 가변저항 ADC 채널 */

/* 함수 프로토타입 */
void sensor_init(void);
uint16_t read_cds_sensor(void);       /* 0-4095 반환 (12비트 ADC) */
uint16_t read_potentiometer(void);    /* 0-4095 반환 (12비트 ADC) */
uint8_t adc_to_brightness(uint16_t adc_value);  /* ADC 값 (0-4095)을 밝기 (0-100)로 변환 */
uint8_t cds_to_brightness(uint16_t cds_value);  /* CdS: 밝은 빛 -> 낮은 밝기, 어두움 -> 높은 밝기 */

#endif /* SENSOR_H_ */
