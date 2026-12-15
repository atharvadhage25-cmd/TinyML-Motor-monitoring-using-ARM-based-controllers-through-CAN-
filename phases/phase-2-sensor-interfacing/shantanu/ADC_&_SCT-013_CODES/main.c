
#include "main.h"
#include "gpio.h"
#include "dma.h"
#include "adc.h"
#include "tim.h"
#include "current_adc.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_DMA_Init();
    MX_ADC1_Init();
    MX_TIM2_Init();

    CurrentADC_Start();

    while (1)
    {
        CurrentADC_Process();

        float motor_current = CurrentADC_GetCurrentRMS();

        (void)motor_current;
    }
}

