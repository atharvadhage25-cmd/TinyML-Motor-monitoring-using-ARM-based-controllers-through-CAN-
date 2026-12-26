#ifndef ADXL345_PROCESSING_H
#define ADXL345_PROCESSING_H

#include "main.h"

void ADXL345_CalculateRMS(int16_t samples[][3],
                          uint8_t count,
                          float *rms_x,
                          float *rms_y,
                          float *rms_z);

void ADXL345_CalculatePeak(int16_t samples[][3],
                           uint8_t count,
                           float *peak_x,
                           float *peak_y,
                           float *peak_z);

#endif
