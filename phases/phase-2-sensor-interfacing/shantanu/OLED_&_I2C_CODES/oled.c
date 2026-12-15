#include "oled_display.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

void OLED_Init(void)
{
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
}

void OLED_ShowReadings(float current,
                       float temperature,
                       float x,
                       float y,
                       float z,
                       uint8_t motor_status)
{
    char text[25];

    ssd1306_Fill(Black);

    ssd1306_SetCursor(15, 0);
    ssd1306_WriteString("MOTOR MONITOR", Font_7x10, White);

    snprintf(text, sizeof(text), "Current: %.2f A", current);
    ssd1306_SetCursor(0, 12);
    ssd1306_WriteString(text, Font_7x10, White);

    snprintf(text, sizeof(text), "Temp: %.1f C", temperature);
    ssd1306_SetCursor(0, 24);
    ssd1306_WriteString(text, Font_7x10, White);

    snprintf(text, sizeof(text), "X:%.2f Y:%.2f", x, y);
    ssd1306_SetCursor(0, 36);
    ssd1306_WriteString(text, Font_7x10, White);

    snprintf(text, sizeof(text), "Z:%.2f g", z);
    ssd1306_SetCursor(0, 48);
    ssd1306_WriteString(text, Font_7x10, White);

    ssd1306_SetCursor(0, 56);

    if (motor_status == 1)
        ssd1306_WriteString("STATUS: HEALTHY", Font_7x10, White);
    else
        ssd1306_WriteString("STATUS: FAULTY", Font_7x10, White);

    ssd1306_UpdateScreen();
}
