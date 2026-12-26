
#include "adxl345.h"

uint8_t ADXL345_Init(void)
{
    uint8_t device_id;

    HAL_Delay(10);

    device_id = ADXL345_ReadRegister(ADXL345_DEVID);

    if (device_id != 0xE5)
    {
        return 0;
    }

    /* Set output data rate to 800 Hz */
    ADXL345_WriteRegister(ADXL345_BW_RATE, 0x0D);

    /* Set full resolution and +/-4g range */
    ADXL345_WriteRegister(ADXL345_DATA_FORMAT, 0x09);
    /* Enable FIFO stream mode */
    ADXL345_WriteRegister(ADXL345_FIFO_CTL, 0x80);

    /* Enable measurement mode */
    ADXL345_WriteRegister(ADXL345_POWER_CTL, 0x08);

    HAL_Delay(10);

    return 1;
}
