#include "main.h"
#include "gpio.h"
#include "spi.h"
#include "adxl345.h"

void SystemClock_Config(void);

int main(void)
{
    ADXL345_Data accel;

    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_SPI1_Init();

    if (ADXL345_Init() != HAL_OK)
    {
        Error_Handler();
    }

    while (1)
    {
        ADXL345_ReadXYZ(&accel);
        HAL_Delay(10);
    }
}
