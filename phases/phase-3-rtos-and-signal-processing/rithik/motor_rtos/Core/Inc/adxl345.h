#ifndef ADXL345_H
#define ADXL345_H

#include "stm32f4xx_hal.h"

#define ADXL345_CS_PORT           GPIOB
#define ADXL345_CS_PIN            GPIO_PIN_0

#define ADXL345_SPI_TIMEOUT       100

#define ADXL345_BW_RATE_VALUE     0x0C
#define ADXL345_DATA_FORMAT_VALUE 0x09
#define ADXL345_POWER_CTL_VALUE   0x08

#define ADXL345_REG_DEVID         0x00
#define ADXL345_REG_BW_RATE       0x2C
#define ADXL345_REG_POWER_CTL     0x2D
#define ADXL345_REG_DATA_FORMAT   0x31
#define ADXL345_REG_DATAX0        0x32

#define ADXL345_DEVICE_ID         0xE5

#define ADXL345_READ_BIT          0x80
#define ADXL345_MULTI_BIT         0x40

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} ADXL345_Data;

HAL_StatusTypeDef ADXL345_SPI_WriteRegister(uint8_t reg, uint8_t value);
HAL_StatusTypeDef ADXL345_SPI_ReadRegisters(uint8_t reg, uint8_t *buffer, uint16_t length);

HAL_StatusTypeDef ADXL345_Init(void);
HAL_StatusTypeDef ADXL345_ReadXYZ(ADXL345_Data *data);

/* Phase 3 additions (adxl345_fifo.c) */
HAL_StatusTypeDef ADXL345_ConfigFifoStream(uint8_t watermark);
uint8_t ADXL345_FifoEntries(void);

#endif
