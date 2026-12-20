/*
 * ADXL345 FIFO and interrupt setup (added in Phase 3 on top of the Phase 2 driver).
 * Register values from the ADXL345 datasheet.
 */
#include "adxl345.h"

#define REG_INT_ENABLE   0x2E
#define REG_INT_MAP      0x2F
#define REG_FIFO_CTL     0x38
#define REG_FIFO_STATUS  0x39

#define BW_RATE_1600HZ   0x0E
#define FIFO_MODE_STREAM 0x80
#define INT_WATERMARK    0x02

HAL_StatusTypeDef ADXL345_ConfigFifoStream(uint8_t watermark)
{
    HAL_StatusTypeDef s;

    /* Standby while changing settings. */
    if ((s = ADXL345_SPI_WriteRegister(ADXL345_REG_POWER_CTL, 0x00)) != HAL_OK) return s;
    if ((s = ADXL345_SPI_WriteRegister(ADXL345_REG_BW_RATE, BW_RATE_1600HZ)) != HAL_OK) return s;
    if ((s = ADXL345_SPI_WriteRegister(ADXL345_REG_DATA_FORMAT, ADXL345_DATA_FORMAT_VALUE)) != HAL_OK) return s;
    if ((s = ADXL345_SPI_WriteRegister(REG_FIFO_CTL, FIFO_MODE_STREAM | (watermark & 0x1F))) != HAL_OK) return s;
    if ((s = ADXL345_SPI_WriteRegister(REG_INT_MAP, 0x00)) != HAL_OK) return s;      /* all on INT1 */
    if ((s = ADXL345_SPI_WriteRegister(REG_INT_ENABLE, INT_WATERMARK)) != HAL_OK) return s;
    return ADXL345_SPI_WriteRegister(ADXL345_REG_POWER_CTL, ADXL345_POWER_CTL_VALUE);  /* measure */
}

uint8_t ADXL345_FifoEntries(void)
{
    uint8_t v = 0;
    if (ADXL345_SPI_ReadRegisters(REG_FIFO_STATUS, &v, 1) != HAL_OK) return 0;
    return v & 0x3F;
}
