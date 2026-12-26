
#include "adxl345.h"
#include "stm32f4xx_hal_spi.h"


extern SPI_HandleTypeDef hspi1;


static void CS_Low(void)
{

	    HAL_GPIO_WritePin(ADXL345_CS_PORT,
	                      ADXL345_CS_PIN,
	                      GPIO_PIN_RESET);

}

static void CS_High(void)
{
    HAL_GPIO_WritePin(ADXL345_CS_PORT,
                      ADXL345_CS_PIN,
                      GPIO_PIN_SET);
}

void ADXL345_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t data[2];

    data[0] = reg & 0x3F;
    data[1] = value;

    CS_Low();

    HAL_SPI_Transmit(&hspi1, data, 2, 100);

    CS_High();
}
uint8_t ADXL345_ReadRegister(uint8_t reg)
{
    uint8_t tx[2] = {0};
    uint8_t rx[2] = {0};

    tx[0] = reg | 0x80;

    CS_Low();

    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);

    CS_High();

    return rx[1];
}

void ADXL345_ReadRaw(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t tx[7] = {0};
    uint8_t rx[7] = {0};

    tx[0] = ADXL345_DATAX0 | 0xC0;

    CS_Low();

    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 7, 100);

    CS_High();

    *x = (int16_t)((rx[2] << 8) | rx[1]);
    *y = (int16_t)((rx[4] << 8) | rx[3]);
    *z = (int16_t)((rx[6] << 8) | rx[5]);
}
void ADXL345_ReadXYZ(float *x, float *y, float *z)
{
    int16_t raw_x, raw_y, raw_z;

    ADXL345_ReadRaw(&raw_x, &raw_y, &raw_z);

    *x = raw_x * 0.0039f;
    *y = raw_y * 0.0039f;
    *z = raw_z * 0.0039f;
}

uint8_t ADXL345_GetFifoEntries(void)
{
    return ADXL345_ReadRegister(ADXL345_FIFO_STATUS) & 0x3F;
}
