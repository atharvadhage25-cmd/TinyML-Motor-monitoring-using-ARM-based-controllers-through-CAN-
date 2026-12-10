
#ifndef CURRENT_ADC_H
#define CURRENT_ADC_H

#include "main.h"

extern uint16_t adc_buffer[256];

extern volatile uint8_t adc_half_ready;
extern volatile uint8_t adc_full_ready;

void CurrentADC_Start(void);

#endif

