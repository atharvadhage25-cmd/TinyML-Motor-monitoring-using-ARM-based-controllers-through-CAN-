#include "lm35.h"
#include "adc.h"

#define ADC_REFERENCE 3.3f
#define ADC_MAX_VALUE 4095.0f
#define SAMPLE_COUNT 16

float LM35_ReadTemperature(void)
{
    uint32_t sum = 0;
    float average;
    float temperature;

    for (int i = 0; i < SAMPLE_COUNT; i++)
    {
        if (HAL_ADC_Start(&hadc3) != HAL_OK)
            Error_Handler();

        if (HAL_ADC_PollForConversion(&hadc3, 10) != HAL_OK)
            Error_Handler();

        sum += HAL_ADC_GetValue(&hadc3);

        HAL_ADC_Stop(&hadc3);
    }

    average = (float)sum / SAMPLE_COUNT;

    temperature = (average * ADC_REFERENCE * 100.0f)
                  / ADC_MAX_VALUE;

    return temperature;
}
