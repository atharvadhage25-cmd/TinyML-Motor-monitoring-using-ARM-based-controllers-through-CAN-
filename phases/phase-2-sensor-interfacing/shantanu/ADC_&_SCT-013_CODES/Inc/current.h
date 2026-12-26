
#ifndef CURRENT_H
#define CURRENT_H

#include "main.h"
#include "current_config.h"

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim2;

extern uint16_t adc_buffer[CURRENT_BUFFER_SIZE];

extern volatile uint32_t adc_average;
extern volatile uint32_t adc_min;
extern volatile uint32_t adc_max;
extern volatile uint32_t adc_peak_to_peak;
extern volatile float current_rms;
extern volatile float adc_ac_rms;
extern volatile float adc_bias;

extern volatile uint64_t sum;
extern volatile uint64_t sum_sq;

extern volatile uint32_t sample_count;

HAL_StatusTypeDef Current_Init(void);
void Current_Process(void);

#endif
