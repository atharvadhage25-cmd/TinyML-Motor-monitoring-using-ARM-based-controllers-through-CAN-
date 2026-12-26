#include "current.h"
#include <math.h>


uint16_t adc_buffer[CURRENT_BUFFER_SIZE];
volatile float current_rms = 0.0f;
volatile uint32_t adc_average = 0;
volatile uint32_t adc_min = 0;
volatile uint32_t adc_max = 0;
volatile uint32_t adc_peak_to_peak = 0;
//static uint8_t current_signal_detected = 0;

static float filtered_current = 0.0f;
volatile float adc_ac_rms = 0.0f;
volatile float adc_bias = 0.0f;

volatile uint64_t sum = 0;
volatile uint64_t sum_sq = 0;

volatile uint32_t sample_count = 0;

volatile uint8_t adc_half_ready = 0;
volatile uint8_t adc_full_ready = 0;


static void Current_ProcessSamples(uint16_t *samples)
{
    uint32_t local_min = 4095;
    uint32_t local_max = 0;
    uint64_t local_sum = 0;
    uint64_t local_sum_sq = 0;

    for (uint32_t i = 0; i < CURRENT_HALF_BUFFER_SIZE; i++)
    {
        uint32_t value = samples[i];

        local_sum += value;
        local_sum_sq += (uint64_t)value * value;

        if (value < local_min)
            local_min = value;

        if (value > local_max)
            local_max = value;
    }

    float mean = (float)local_sum / CURRENT_HALF_BUFFER_SIZE;

    static uint8_t bias_initialized = 0;

    if (!bias_initialized)
    {
        adc_bias = mean;
        bias_initialized = 1;
    }
    else
    {
        adc_bias += CURRENT_BIAS_ALPHA * (mean - adc_bias);
    }

    float squared_deviation = 0.0f;

    for (uint32_t i = 0; i < CURRENT_HALF_BUFFER_SIZE; i++)
    {
        float deviation = (float)samples[i] - mean;
        squared_deviation += deviation * deviation;
    }

    sum = local_sum;
    sum_sq = local_sum_sq;
    sample_count = CURRENT_HALF_BUFFER_SIZE;

    adc_average = (uint32_t)mean;
    adc_min = local_min;
    adc_max = local_max;
    adc_peak_to_peak = local_max - local_min;

    adc_ac_rms = sqrtf(squared_deviation /
                       (float)CURRENT_HALF_BUFFER_SIZE);

    if (adc_ac_rms <= CURRENT_NOISE_THRESHOLD_COUNTS)
    {
        filtered_current = 0.0f;
        current_rms = 0.0f;
        return;
    }

    float adc_voltage_rms = (adc_ac_rms *
                             CURRENT_ADC_REFERENCE_VOLTAGE) /
                             CURRENT_ADC_RESOLUTION;

    float sensor_voltage_rms = adc_voltage_rms /
                               CURRENT_INPUT_DIVIDER_RATIO;

    float calculated_current = sensor_voltage_rms *
                               (CURRENT_SENSOR_RATING /
                                CURRENT_SENSOR_OUTPUT_VOLTAGE) *
                               CURRENT_CALIBRATION_FACTOR;

    filtered_current += CURRENT_FILTER_ALPHA *
                        (calculated_current - filtered_current);

    current_rms = filtered_current;
}


HAL_StatusTypeDef Current_Init(void)
{
    if (HAL_ADC_Start_DMA(&hadc1,
                          (uint32_t *)adc_buffer,
                          CURRENT_BUFFER_SIZE) != HAL_OK)
    {
        return HAL_ERROR;
    }

    if (HAL_TIM_Base_Start(&htim2) != HAL_OK)
    {
        HAL_ADC_Stop_DMA(&hadc1);
        return HAL_ERROR;
    }

    return HAL_OK;
}


void Current_Process(void)
{
    if (adc_half_ready)
    {
        adc_half_ready = 0;
        Current_ProcessSamples(&adc_buffer[0]);
    }

    if (adc_full_ready)
    {
        adc_full_ready = 0;
        Current_ProcessSamples(&adc_buffer[CURRENT_HALF_BUFFER_SIZE]);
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
