float temperature = 0.0f;
uint32_t temp_tick = 0;

while (1)
{
    CurrentADC_Process();

    if (HAL_GetTick() - temp_tick >= 500)
    {
        temp_tick = HAL_GetTick();

        temperature = LM35_ReadTemperature();
    }
}
