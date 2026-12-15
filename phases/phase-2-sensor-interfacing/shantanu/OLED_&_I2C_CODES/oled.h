#ifndef OLED_H
#define OLED_H

#include "main.h"

void OLED_Init(void);

void OLED_ShowReadings(float current,
                       float temperature,
                       float x,
                       float y,
                       float z,
                       uint8_t motor_status);

#endif
