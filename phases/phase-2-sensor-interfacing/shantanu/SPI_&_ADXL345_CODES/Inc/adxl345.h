
#ifndef ADXL345_H
#define ADXL345_H

#include "main.h"

/* ADXL345 register addresses */
#define ADXL345_DEVID        0x00
#define ADXL345_POWER_CTL    0x2D
#define ADXL345_DATA_FORMAT  0x31
#define ADXL345_BW_RATE      0x2C
#define ADXL345_DATAX0       0x32
#define ADXL345_FIFO_CTL     0x38
#define ADXL345_FIFO_STATUS  0x39
/* Chip select pin */
#define ADXL345_CS_PORT GPIOB
#define ADXL345_CS_PIN  GPIO_PIN_0


uint8_t ADXL345_Init(void);
void ADXL345_WriteRegister(uint8_t reg, uint8_t value);
uint8_t ADXL345_ReadRegister(uint8_t reg);
void ADXL345_ReadXYZ(float *x, float *y, float *z);
void ADXL345_CollectData(void);
void ADXL345_ReadRaw(int16_t *x, int16_t *y, int16_t *z);
uint8_t ADXL345_GetFifoEntries(void);
uint8_t ADXL345_ReadFifo(int16_t samples[][3], uint8_t max_samples);

float ADXL345_GetX(void);
float ADXL345_GetY(void);
float ADXL345_GetZ(void);

#endif
