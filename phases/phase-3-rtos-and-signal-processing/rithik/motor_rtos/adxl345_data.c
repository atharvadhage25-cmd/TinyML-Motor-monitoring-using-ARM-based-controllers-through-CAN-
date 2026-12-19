#include "adxl345.h"

HAL_StatusTypeDef ADXL345_ReadXYZ(ADXL345_Data *data)
{
    uint8_t raw[6];

    if (data == NULL)
    {
        return HAL_ERROR;
    }

    HAL_StatusTypeDef status = ADXL345_SPI_ReadRegisters(ADXL345_REG_DATAX0, raw, 6);
    if (status != HAL_OK)
    {
        return status;
    }

    data->x = (int16_t)((raw[1] << 8) | raw[0]);
    data->y = (int16_t)((raw[3] << 8) | raw[2]);
    data->z = (int16_t)((raw[5] << 8) | raw[4]);

    return HAL_OK;
}
