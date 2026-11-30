/*
 * 7-Segment Display Control Header
 * Purpose: Display mode number and timer countdown on 7-segment
 */

#ifndef DISPLAY_H_
#define DISPLAY_H_

#include "device_registers.h"

/* 7-Segment Pin Configuration */
#define SEGMENT_PORT_INDEX PCC_PORTD_INDEX
#define SEGMENT_PORT       PORTD
#define SEGMENT_DATA_PINS  0x000000FE  /* PTD1-PTD7 for segment A-G */
#define SEGMENT_SEL_PINS   0x00000F00  /* PTD8-PTD11 for digit select */

/* Segment codes for digits 0-9 */
#define SEG_CODE_0  0x7E
#define SEG_CODE_1  0x0C
#define SEG_CODE_2  0xB6
#define SEG_CODE_3  0x9E
#define SEG_CODE_4  0xCC
#define SEG_CODE_5  0xDA
#define SEG_CODE_6  0xFA
#define SEG_CODE_7  0x4E
#define SEG_CODE_8  0xFE
#define SEG_CODE_9  0xCE

/* Function prototypes */
void display_init(void);
void display_digit(uint8_t digit, uint8_t position);  /* position: 0-3 (D8-D11) */
void display_number(uint16_t number);                  /* Display up to 4-digit number */
void display_mode(uint8_t mode);                       /* Display mode number 0-3 */
void display_clear(void);

#endif /* DISPLAY_H_ */
