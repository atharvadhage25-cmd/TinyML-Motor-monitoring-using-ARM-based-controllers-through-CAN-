
#include "adxl345.h"

static float accel_x;
static float accel_y;
static float accel_z;

void ADXL345_CollectData(void)
{
    ADXL345_ReadXYZ(&accel_x, &accel_y, &accel_z);
}

float ADXL345_GetX(void)
{
    return accel_x;
}

float ADXL345_GetY(void)
{
    return accel_y;
}

float ADXL345_GetZ(void)
{
    return accel_z;
}
uint8_t ADXL345_ReadFifo(int16_t samples[][3], uint8_t max_samples)
{
    uint8_t count = ADXL345_GetFifoEntries();

    if (count > max_samples)
    {
        count = max_samples;
    }

    for (uint8_t i = 0; i < count; i++)
    {
        ADXL345_ReadRaw(&samples[i][0],
                        &samples[i][1],
                        &samples[i][2]);
    }

    return count;
}
