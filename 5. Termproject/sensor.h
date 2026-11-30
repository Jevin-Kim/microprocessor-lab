/*
 * Sensor Input Header
 * Purpose: Handle CdS luminosity sensor and potentiometer ADC inputs
 */

#ifndef SENSOR_H_
#define SENSOR_H_

#include "device_registers.h"

/* ADC Channel Configuration */
#define CDS_SENSOR_CHANNEL     13   /* CdS sensor ADC channel */
#define POTENTIOMETER_CHANNEL  12   /* Potentiometer ADC channel */

/* Function prototypes */
void sensor_init(void);
uint16_t read_cds_sensor(void);       /* Returns 0-4095 (12-bit ADC) */
uint16_t read_potentiometer(void);    /* Returns 0-4095 (12-bit ADC) */
uint8_t adc_to_brightness(uint16_t adc_value);  /* Converts ADC value (0-4095) to brightness (0-100) */
uint8_t cds_to_brightness(uint16_t cds_value);  /* CdS: bright light -> low brightness, dark -> high brightness */

#endif /* SENSOR_H_ */
