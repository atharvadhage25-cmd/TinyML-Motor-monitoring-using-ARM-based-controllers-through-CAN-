#include "adxl345.h"
#include "main.h"

extern SPI_HandleTypeDef hspi1;   /* created by CubeMX in main.c */

static void cs_low(void)
{
    HAL_GPIO_WritePin(ADXL345_CS_PORT, ADXL345_CS_PIN, GPIO_PIN_RESET);
}

static void cs_high(void)
{
    HAL_GPIO_WritePin(ADXL345_CS_PORT, ADXL345_CS_PIN, GPIO_PIN_SET);
}

HAL_StatusTypeDef ADXL345_SPI_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { reg, value };

    cs_low();
    HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, tx, 2, ADXL345_SPI_TIMEOUT);
    cs_high();

    return status;
}

HAL_StatusTypeDef ADXL345_SPI_ReadRegisters(uint8_t reg, uint8_t *buffer, uint16_t length)
{
    uint8_t command = ADXL345_READ_BIT | reg;

    if (length > 1)
    {
        command |= ADXL345_MULTI_BIT;
    }

    cs_low();

    HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, &command, 1, ADXL345_SPI_TIMEOUT);
    if (status == HAL_OK)
    {
        status = HAL_SPI_Receive(&hspi1, buffer, length, ADXL345_SPI_TIMEOUT);
    }

    cs_high();

    return status;
}
