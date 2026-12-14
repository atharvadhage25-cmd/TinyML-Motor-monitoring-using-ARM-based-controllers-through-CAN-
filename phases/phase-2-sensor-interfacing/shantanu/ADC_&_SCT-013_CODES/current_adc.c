
#include "current_adc.h"
#include "adc.h"
#include "tim.h"

uint16_t adc_buffer[256];

volatile uint8_t adc_half_ready = 0;
volatile uint8_t adc_full_ready = 0;

void CurrentADC_Start(void)
{
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 256) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_TIM_Base_Start(&htim2) != HAL_OK)
    {
        Error_Handler();
    }
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_half_ready = 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_full_ready = 1;
    }
}

