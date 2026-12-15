
#include "current_adc.h"
#include "adc.h"
#include "tim.h"
#include <math.h>

#define ADC_SIZE 256
#define HALF_SIZE 128
#define RMS_SIZE 400

#define ADC_REFERENCE 3.3f
#define ADC_MAX 4095.0f

#define SENSOR_SENSITIVITY 30.0f
#define CIRCUIT_GAIN 1.0f
#define CALIBRATION_FACTOR 1.0f

static uint16_t adc_buffer[ADC_SIZE];
static uint16_t rms_buffer[RMS_SIZE];

static volatile uint16_t index = 0;
static volatile uint8_t data_ready = 0;

static float current_rms = 0.0f;

void CurrentADC_Start(void)
{
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer,
                          ADC_SIZE) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_TIM_Base_Start(&htim2) != HAL_OK)
    {
        Error_Handler();
    }
}

static void AddSamples(uint16_t *data)
{
    if (data_ready)
        return;

    for (uint16_t i = 0; i < HALF_SIZE && index < RMS_SIZE; i++)
    {
        rms_buffer[index++] = data[i];
    }

    if (index == RMS_SIZE)
        data_ready = 1;
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        AddSamples(adc_buffer);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        AddSamples(&adc_buffer[HALF_SIZE]);
}

static float CalculateRMS(uint16_t *data, uint16_t size)
{
    float offset = 0.0f;
    float sum = 0.0f;

    for (uint16_t i = 0; i < size; i++)
        offset += data[i];

    offset /= size;

    for (uint16_t i = 0; i < size; i++)
    {
        float value = (float)data[i] - offset;
        sum += value * value;
    }

    return sqrtf(sum / size);
}

static float CalculateCurrent(float adc_rms)
{
    float voltage = adc_rms * (ADC_REFERENCE / ADC_MAX);

    float sensor_voltage = voltage / CIRCUIT_GAIN;

    return sensor_voltage * SENSOR_SENSITIVITY *
           CALIBRATION_FACTOR;
}

void CurrentADC_Process(void)
{
    if (data_ready)
    {
        float adc_rms = CalculateRMS(rms_buffer, RMS_SIZE);

        current_rms = CalculateCurrent(adc_rms);

        __disable_irq();

        index = 0;
        data_ready = 0;

        __enable_irq();
    }
}

float CurrentADC_GetCurrentRMS(void)
{
    return current_rms;
}

