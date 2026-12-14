#include "adxl345.h"

HAL_StatusTypeDef ADXL345_Init(void)
{
    uint8_t id = 0;
    HAL_StatusTypeDef status;

    HAL_GPIO_WritePin(ADXL345_CS_PORT, ADXL345_CS_PIN, GPIO_PIN_SET);
    HAL_Delay(10);

    status = ADXL345_SPI_ReadRegisters(ADXL345_REG_DEVID, &id, 1);
    if (status != HAL_OK)
    {
        return status;
    }

    if (id != ADXL345_DEVICE_ID)
    {
        return HAL_ERROR;
    }

    status = ADXL345_SPI_WriteRegister(ADXL345_REG_BW_RATE, ADXL345_BW_RATE_VALUE);
    if (status != HAL_OK)
    {
        return status;
    }

    status = ADXL345_SPI_WriteRegister(ADXL345_REG_DATA_FORMAT, ADXL345_DATA_FORMAT_VALUE);
    if (status != HAL_OK)
    {
        return status;
    }

    return ADXL345_SPI_WriteRegister(ADXL345_REG_POWER_CTL, ADXL345_POWER_CTL_VALUE);
}
