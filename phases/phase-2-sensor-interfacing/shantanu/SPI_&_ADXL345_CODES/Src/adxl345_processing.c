#include "adxl345_processing.h"
#include <math.h>

void ADXL345_CalculateRMS(int16_t samples[][3],
                          uint8_t count,
                          float *rms_x,
                          float *rms_y,
                          float *rms_z)
{
    float mean[3] = {0};
    float sum[3] = {0};

    if (count == 0)
    {
        *rms_x = 0;
        *rms_y = 0;
        *rms_z = 0;
        return;
    }

    for (uint8_t i = 0; i < count; i++)
    {
        for (uint8_t axis = 0; axis < 3; axis++)
        {
            mean[axis] += samples[i][axis];
        }
    }

    for (uint8_t axis = 0; axis < 3; axis++)
    {
        mean[axis] /= count;
    }

    for (uint8_t i = 0; i < count; i++)
    {
        for (uint8_t axis = 0; axis < 3; axis++)
        {
            float value = samples[i][axis] - mean[axis];
            sum[axis] += value * value;
        }
    }

    *rms_x = sqrtf(sum[0] / count) * 0.0039f;
    *rms_y = sqrtf(sum[1] / count) * 0.0039f;
    *rms_z = sqrtf(sum[2] / count) * 0.0039f;
}

void ADXL345_CalculatePeak(int16_t samples[][3],
                           uint8_t count,
                           float *peak_x,
                           float *peak_y,
                           float *peak_z)
{
    float mean[3] = {0};
    float peak[3] = {0};

    if (count == 0)
    {
        *peak_x = 0;
        *peak_y = 0;
        *peak_z = 0;
        return;
    }

    for (uint8_t i = 0; i < count; i++)
    {
        for (uint8_t axis = 0; axis < 3; axis++)
        {
            mean[axis] += samples[i][axis];
        }
    }

    for (uint8_t axis = 0; axis < 3; axis++)
    {
        mean[axis] /= count;
    }

    for (uint8_t i = 0; i < count; i++)
    {
        for (uint8_t axis = 0; axis < 3; axis++)
        {
            float value = samples[i][axis] - mean[axis];

            if (value < 0)
            {
                value = -value;
            }

            if (value > peak[axis])
            {
                peak[axis] = value;
            }
        }
    }

    *peak_x = peak[0] * 0.0039f;
    *peak_y = peak[1] * 0.0039f;
    *peak_z = peak[2] * 0.0039f;
}
