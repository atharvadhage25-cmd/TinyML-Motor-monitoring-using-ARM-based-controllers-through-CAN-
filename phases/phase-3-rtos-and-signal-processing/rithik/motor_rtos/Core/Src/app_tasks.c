/*
 * Phase 3 firmware for the motor monitor (STM32F407 Discovery, FreeRTOS).
 *
 *   ADXL345 INT1 --notify--> vib  --window ready--+
 *   ADC1 DMA     --notify--> cur  --window ready--+--> feat --queue--> log  (UART CSV)
 *   temp (100 ms) ---------------- queue ---------+           \-overwrite-> disp (OLED)
 *   wdg: feeds the IWDG only while every task keeps running; prints an RTT report.
 *
 * Each peripheral has one owner task: SPI1 vib, ADC1 cur, ADC3 temp,
 * I2C1 disp, USART2 log. So no mutexes are needed.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "SEGGER_RTT.h"
#if SYSVIEW_ENABLE
#include "SEGGER_SYSVIEW.h"
#define SYSVIEW_BUF_BYTES  32768   /* snapshot buffer, about 1.5 s of events */
#endif
#include "adxl345.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "motor_features.h"
#include "app_config.h"
#include "app_tasks.h"

/* Peripheral handles created by CubeMX in main.c */
extern ADC_HandleTypeDef  hadc1;
extern ADC_HandleTypeDef  hadc3;
extern TIM_HandleTypeDef  htim2;
extern I2C_HandleTypeDef  hi2c1;
extern UART_HandleTypeDef huart2;
extern IWDG_HandleTypeDef hiwdg;

/* ---- Feature vector: one per 0.64 s window ----------------------------- */
typedef struct
{
    uint32_t window;            /* window counter                          */
    uint32_t t_ms;              /* time stamp                              */
    TimeFeatures vib[3];        /* X, Y, Z in g                            */
    float vib_band[FEAT_NUM_BANDS]; /* energy of |a| in g^2 per band       */
    TimeFeatures cur;           /* amps (instantaneous, mean removed)      */
    float temp_c;               /* mean temperature over the window        */
    uint8_t status;             /* STATUS_* bits                           */
} FeatureVector;

#define STATUS_VIB_ERR   0x01u
#define STATUS_VIB_LOST  0x02u   /* a window was overwritten before use    */
#define STATUS_CUR_LOST  0x04u
#define STATUS_TEMP_ERR  0x08u

/* ---- Task handles, queues, notification bits --------------------------- */
static TaskHandle_t hVib, hCur, hTemp, hFeat, hLog, hDisp, hWdg;
static QueueHandle_t qTemp;      /* float, latest temperatures             */
static QueueHandle_t qDisp;      /* FeatureVector, length 1, overwrite     */
static QueueHandle_t qLog;       /* FeatureVector, length 4                */

#define NB_CUR_HALF   (1u << 0)  /* cur: DMA half transfer                 */
#define NB_CUR_FULL   (1u << 1)  /* cur: DMA transfer complete             */
#define NB_VIB_READY  (1u << 0)  /* feat: vibration window ready           */
#define NB_CUR_READY  (1u << 1)  /* feat: current window ready             */

/* ---- Shared data: double buffers handed from producer to feat ---------- */
static int16_t  vib_win[2][3][VIB_WINDOW];
static volatile uint8_t vib_ready_idx;
static uint16_t cur_win[2][CUR_WINDOW];
static volatile uint8_t cur_ready_idx;
static volatile uint8_t feat_busy_vib = 0xFF, feat_busy_cur = 0xFF;

static uint16_t adc_dma_buf[CUR_DMA_LEN];   /* DMA target: normal SRAM, not CCM */

/* ---- Health ------------------------------------------------------------ */
static volatile uint32_t beat[7];            /* one counter per task         */
enum { B_VIB, B_CUR, B_TEMP, B_FEAT, B_LOG, B_DISP, B_WDG };
static volatile uint32_t vib_lost, cur_lost, vib_read_err, log_tx_err;
static uint8_t adxl_ok;
static volatile uint8_t status_flags;

/* ------------------------------------------------------------------------ */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------ */

/* Fixed-point float to text (newlib-nano printf has no %f). */
static int fmt_fixed(char *buf, size_t size, float v, int decimals)
{
    int32_t scale = 1;
    for (int i = 0; i < decimals; i++) scale *= 10;
    int neg = v < 0.0f;
    if (neg) v = -v;
    int32_t whole = (int32_t)v;
    int32_t frac  = (int32_t)((v - (float)whole) * (float)scale + 0.5f);
    if (frac >= scale) { whole++; frac -= scale; }
    if (decimals == 0)
        return snprintf(buf, size, "%s%ld", neg ? "-" : "", (long)whole);
    return snprintf(buf, size, "%s%ld.%0*ld", neg ? "-" : "", (long)whole, decimals, (long)frac);
}

/* Append one value and a comma. */
static size_t csv_add(char *line, size_t pos, size_t size, float v, int decimals)
{
    if (pos >= size) return pos;
    int n = fmt_fixed(line + pos, size - pos, v, decimals);
    if (n < 0) return pos;
    pos += (size_t)n;
    if (pos < size - 1) line[pos++] = ',';
    line[pos] = '\0';
    return pos;
}

/* ------------------------------------------------------------------------ */
/* Interrupt callbacks (short: they only wake a task)                        */
/* ------------------------------------------------------------------------ */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_1 /* PB1 = ADXL345 INT1 */ && hVib != NULL)
    {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(hVib, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1 && hCur != NULL)
    {
        BaseType_t woken = pdFALSE;
        xTaskNotifyFromISR(hCur, NB_CUR_HALF, eSetBits, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1 && hCur != NULL)
    {
        BaseType_t woken = pdFALSE;
        xTaskNotifyFromISR(hCur, NB_CUR_FULL, eSetBits, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && hLog != NULL)
    {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(hLog, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

/* ------------------------------------------------------------------------ */
/* Tasks                                                                     */
/* ------------------------------------------------------------------------ */

/* Vibration: woken by the FIFO watermark interrupt (every 10 ms). The 20 ms
   timeout drains the FIFO anyway if an interrupt edge was missed. */
static void vVibTask(void *arg)
{
    (void)arg;
    uint8_t w = 0;
    uint32_t n = 0;
    ADXL345_Data d;

    /* Enable the INT1 interrupt only now, when this task can receive it. */
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_1);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);

#if BENCH_TEST
    /* Bench test: 16 samples of a known signal every 10 ms (1600 Hz). */
    TickType_t last = xTaskGetTickCount();
    uint32_t k = 0;
    (void)d;
    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(10));
        beat[B_VIB]++;
        for (uint32_t i = 0; i < VIB_WATERMARK; i++, k++)
        {
            float t = (float)k / VIB_FS_HZ;
            float z = 1.0f + 0.3f * sinf(6.2831853f * 25.0f * t) + 0.1f * sinf(6.2831853f * 300.0f * t);
            vib_win[w][0][n] = 0;
            vib_win[w][1][n] = 0;
            vib_win[w][2][n] = (int16_t)lrintf(z / VIB_G_PER_LSB);
            if (++n == VIB_WINDOW)
            {
                if (feat_busy_vib == w) vib_lost++;
                vib_ready_idx = w;
                xTaskNotify(hFeat, NB_VIB_READY, eSetBits);
                w ^= 1u;
                n = 0;
            }
        }
    }
#endif

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20));
        beat[B_VIB]++;
        if (!adxl_ok) continue;

        uint8_t entries = ADXL345_FifoEntries();
        for (uint8_t i = 0; i < entries; i++)
        {
            if (ADXL345_ReadXYZ(&d) != HAL_OK) { vib_read_err++; break; }
            vib_win[w][0][n] = d.x;
            vib_win[w][1][n] = d.y;
            vib_win[w][2][n] = d.z;
            if (++n == VIB_WINDOW)
            {
                if (feat_busy_vib == w) vib_lost++;      /* should never happen */
                vib_ready_idx = w;
                xTaskNotify(hFeat, NB_VIB_READY, eSetBits);
                w ^= 1u;
                n = 0;
            }
        }
    }
}

/* Current: woken by DMA half/full (every 64 ms); copies 128 samples each time. */
static void vCurTask(void *arg)
{
    (void)arg;
    uint8_t w = 0;
    uint32_t n = 0;
    uint32_t bits;

    /* Start current sampling here, so the DMA callbacks find this task running:
       TIM2 TRGO (2 kHz) -> ADC1 -> DMA (circular). */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buf, CUR_DMA_LEN) != HAL_OK ||
        HAL_TIM_Base_Start(&htim2) != HAL_OK)
    {
        status_flags |= STATUS_CUR_LOST;
        SEGGER_RTT_WriteString(0, "current ADC start failed\r\n");
    }

    for (;;)
    {
        xTaskNotifyWait(0, NB_CUR_HALF | NB_CUR_FULL, &bits, pdMS_TO_TICKS(200));
        beat[B_CUR]++;
        for (int half = 0; half < 2; half++)
        {
            uint32_t mask = half ? NB_CUR_FULL : NB_CUR_HALF;
            if (!(bits & mask)) continue;
            const uint16_t *src = &adc_dma_buf[half ? CUR_DMA_LEN / 2 : 0];
            memcpy(&cur_win[w][n], src, (CUR_DMA_LEN / 2) * sizeof(uint16_t));
            n += CUR_DMA_LEN / 2;
            if (n == CUR_WINDOW)
            {
                if (feat_busy_cur == w) cur_lost++;
                cur_ready_idx = w;
                xTaskNotify(hFeat, NB_CUR_READY, eSetBits);
                w ^= 1u;
                n = 0;
            }
        }
    }
}

/* Temperature: LM35 on ADC3, every 100 ms, average of 16 conversions. */
static void vTempTask(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(TEMP_PERIOD_MS));
        beat[B_TEMP]++;

        uint32_t sum = 0, ok = 0;
        for (uint32_t i = 0; i < TEMP_AVG_SAMPLES; i++)
        {
            if (HAL_ADC_Start(&hadc3) == HAL_OK &&
                HAL_ADC_PollForConversion(&hadc3, 5) == HAL_OK)
            {
                sum += HAL_ADC_GetValue(&hadc3);
                ok++;
            }
            HAL_ADC_Stop(&hadc3);
        }
        if (ok == 0) { status_flags |= STATUS_TEMP_ERR; continue; }

        float counts = (float)sum / (float)ok;
        float temp_c = counts * ADC_VREF * 100.0f / ADC_FULL_SCALE;   /* 10 mV per degC */
        xQueueSend(qTemp, &temp_c, 0);   /* if full, features is late: drop */
    }
}

/* Features: waits until both a vibration and a current window are ready. */
static void vFeatTask(void *arg)
{
    (void)arg;
    static float x[FEAT_FFT_N];
    static float fft_work[2 * FEAT_FFT_N];
    static const float band_edges[FEAT_NUM_BANDS + 1] = { 0.0f, 50.0f, 200.0f, 400.0f, 800.1f };
    static FeatureVector fv;
    uint32_t pending = 0, bits;
    uint32_t window = 0;
    float last_temp = 0.0f;

    for (;;)
    {
        xTaskNotifyWait(0, NB_VIB_READY | NB_CUR_READY, &bits, pdMS_TO_TICKS(2000));
        beat[B_FEAT]++;
        pending |= bits;
        if ((pending & (NB_VIB_READY | NB_CUR_READY)) != (NB_VIB_READY | NB_CUR_READY))
            continue;
        pending = 0;

        uint8_t vi = vib_ready_idx, ci = cur_ready_idx;
        feat_busy_vib = vi;
        feat_busy_cur = ci;

        memset(&fv, 0, sizeof fv);
        fv.window = ++window;
        fv.t_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;

        /* Vibration: per-axis time features in g */
        for (int a = 0; a < 3; a++)
        {
            for (uint32_t i = 0; i < VIB_WINDOW; i++)
                x[i] = (float)vib_win[vi][a][i] * VIB_G_PER_LSB;
            Feat_Time(x, VIB_WINDOW, &fv.vib[a]);
        }
        /* Vibration: band energies of the acceleration magnitude */
        for (uint32_t i = 0; i < VIB_WINDOW; i++)
        {
            float ax = vib_win[vi][0][i] * VIB_G_PER_LSB;
            float ay = vib_win[vi][1][i] * VIB_G_PER_LSB;
            float az = vib_win[vi][2][i] * VIB_G_PER_LSB;
            x[i] = __builtin_sqrtf(ax * ax + ay * ay + az * az);
        }
        Feat_BandEnergy(x, VIB_FS_HZ, band_edges, fv.vib_band, fft_work);
        feat_busy_vib = 0xFF;

        /* Current: ADC counts -> volts -> amps; Feat_Time removes the 1.65 V bias */
        static float cx[CUR_WINDOW];
        for (uint32_t i = 0; i < CUR_WINDOW; i++)
            cx[i] = (float)cur_win[ci][i] * (ADC_VREF / ADC_FULL_SCALE) * CUR_AMPS_PER_VOLT;
        Feat_Time(cx, CUR_WINDOW, &fv.cur);
        feat_busy_cur = 0xFF;

        /* Temperature: mean of the readings received during this window */
        float t, tsum = 0.0f;
        uint32_t tn = 0;
        while (xQueueReceive(qTemp, &t, 0) == pdTRUE) { tsum += t; tn++; }
        if (tn) last_temp = tsum / (float)tn;
        fv.temp_c = last_temp;

        fv.status = status_flags;
        if (!adxl_ok && !BENCH_TEST) fv.status |= STATUS_VIB_ERR;
        if (vib_lost)     fv.status |= STATUS_VIB_LOST;
        if (cur_lost)     fv.status |= STATUS_CUR_LOST;

        xQueueOverwrite(qDisp, &fv);
        xQueueSend(qLog, &fv, 0);
    }
}

/* Logger: one CSV line per feature vector on USART2 (PA2, 115200 8N1). */
static void vLogTask(void *arg)
{
    (void)arg;
    static FeatureVector fv;
    static char line[400];
    static const char header[] =
        "window,t_ms,"
        "vx_rms,vx_peak,vx_p2p,vx_crest,vy_rms,vy_peak,vy_p2p,vy_crest,vz_rms,vz_peak,vz_p2p,vz_crest,"
        "vb0_0_50,vb1_50_200,vb2_200_400,vb3_400_800,"
        "i_rms,i_peak,i_crest,temp_c,status\r\n";

    HAL_UART_Transmit(&huart2, (uint8_t *)header, sizeof header - 1, 100);
#if BENCH_TEST
    SEGGER_RTT_WriteString(0, header);
#endif

    for (;;)
    {
        if (xQueueReceive(qLog, &fv, pdMS_TO_TICKS(2000)) != pdTRUE)
        {
            beat[B_LOG]++;          /* alive, just nothing to send */
            continue;
        }
        beat[B_LOG]++;

        size_t p = (size_t)snprintf(line, sizeof line, "%lu,%lu,",
                                    (unsigned long)fv.window, (unsigned long)fv.t_ms);
        for (int a = 0; a < 3; a++)
        {
            p = csv_add(line, p, sizeof line, fv.vib[a].rms, 4);
            p = csv_add(line, p, sizeof line, fv.vib[a].peak, 4);
            p = csv_add(line, p, sizeof line, fv.vib[a].p2p, 4);
            p = csv_add(line, p, sizeof line, fv.vib[a].crest, 3);
        }
        for (uint32_t b = 0; b < FEAT_NUM_BANDS; b++)
            p = csv_add(line, p, sizeof line, fv.vib_band[b] * 1000.0f, 4);  /* milli-g^2 */
        p = csv_add(line, p, sizeof line, fv.cur.rms, 3);
        p = csv_add(line, p, sizeof line, fv.cur.peak, 3);
        p = csv_add(line, p, sizeof line, fv.cur.crest, 3);
        p = csv_add(line, p, sizeof line, fv.temp_c, 2);
        snprintf(line + p, sizeof line - p, "%u\r\n", (unsigned)fv.status);

#if BENCH_TEST
        SEGGER_RTT_WriteString(0, line);   /* no USB-UART adapter needed */
#endif
        if (HAL_UART_Transmit_IT(&huart2, (uint8_t *)line, (uint16_t)strlen(line)) != HAL_OK ||
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) == 0)
        {
            log_tx_err++;
            HAL_UART_AbortTransmit(&huart2);
        }
    }
}

/* Display: latest values on the SSD1306 every 500 ms. */
static void vDispTask(void *arg)
{
    (void)arg;
    static FeatureVector fv;
    char txt[24], a[12], b[12], c[12];
    TickType_t last = xTaskGetTickCount();

    /* Probe the OLED once. Without it the HAL I2C calls busy-wait on timeouts
       and starve the lower-priority feat and log tasks, so skip all I2C then. */
    uint8_t disp_ok = (HAL_I2C_IsDeviceReady(&hi2c1, SSD1306_I2C_ADDR, 2, 10) == HAL_OK);
    if (disp_ok) ssd1306_Init();
    else SEGGER_RTT_WriteString(0, "OLED not found: display disabled\r\n");

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(DISP_PERIOD_MS));
        beat[B_DISP]++;
        if (!disp_ok) continue;

        ssd1306_Fill(Black);
        ssd1306_SetCursor(14, 0);
        ssd1306_WriteString("MOTOR MONITOR", Font_7x10, White);

        if (xQueuePeek(qDisp, &fv, 0) != pdTRUE)
        {
            ssd1306_SetCursor(0, 24);
            ssd1306_WriteString("waiting for data", Font_6x8, White);
        }
        else
        {
            fmt_fixed(a, sizeof a, fv.vib[0].rms, 3);
            fmt_fixed(b, sizeof b, fv.vib[1].rms, 3);
            fmt_fixed(c, sizeof c, fv.vib[2].rms, 3);
            snprintf(txt, sizeof txt, "rms g %s %s", a, b);
            ssd1306_SetCursor(0, 14); ssd1306_WriteString(txt, Font_6x8, White);
            snprintf(txt, sizeof txt, "      %s", c);
            ssd1306_SetCursor(0, 23); ssd1306_WriteString(txt, Font_6x8, White);

            fmt_fixed(a, sizeof a, fv.cur.rms, 2);
            snprintf(txt, sizeof txt, "Current %s A", a);
            ssd1306_SetCursor(0, 34); ssd1306_WriteString(txt, Font_6x8, White);

            fmt_fixed(a, sizeof a, fv.temp_c, 1);
            snprintf(txt, sizeof txt, "Temp    %s C", a);
            ssd1306_SetCursor(0, 44); ssd1306_WriteString(txt, Font_6x8, White);

            /* No Normal/Abnormal yet: the TinyML model comes in Phase 4. */
            ssd1306_SetCursor(0, 55);
            ssd1306_WriteString(fv.status ? "SENSOR CHECK" : "SENSORS OK", Font_6x8, White);
        }
        ssd1306_UpdateScreen();
    }
}

/* Watchdog: refresh the IWDG only if every task has run since the last check.
   Also prints a status report over RTT every 2 s. */
static void vWdgTask(void *arg)
{
    (void)arg;
    static const char *const name[7] = { "vib", "cur", "temp", "feat", "log", "disp", "wdg" };
    TaskHandle_t const *h[7] = { &hVib, &hCur, &hTemp, &hFeat, &hLog, &hDisp, &hWdg };
    uint32_t prev[7] = { 0 };
    uint32_t cycle = 0;
    TickType_t last = xTaskGetTickCount();

#if SYSVIEW_ENABLE
    SEGGER_SYSVIEW_Start();     /* scheduler is running now */
#endif

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(WDG_PERIOD_MS));
        beat[B_WDG]++;
        if (++cycle % WDG_CHECK_EVERY) continue;

        int healthy = 1;
        for (int i = 0; i < 7; i++)
            if (beat[i] == prev[i]) healthy = 0;

        if (healthy) HAL_IWDG_Refresh(&hiwdg);   /* otherwise the IWDG resets the MCU in ~4 s */

        SEGGER_RTT_printf(0, "\r\n[%u ms] %s  lost vib %u cur %u  spi err %u  uart err %u\r\n",
                          (unsigned)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                          healthy ? "healthy" : "TASK STALLED",
                          (unsigned)vib_lost, (unsigned)cur_lost,
                          (unsigned)vib_read_err, (unsigned)log_tx_err);
        for (int i = 0; i < 7; i++)
        {
            SEGGER_RTT_printf(0, "  %s runs/2s %u  free stack %u words\r\n", name[i],
                              (unsigned)(beat[i] - prev[i]),
                              (unsigned)uxTaskGetStackHighWaterMark(*h[i]));
            prev[i] = beat[i];
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Start-up                                                                  */
/* ------------------------------------------------------------------------ */

void App_Init(void)
{
    uint8_t id = 0;

    SEGGER_RTT_Init();
    SEGGER_RTT_WriteString(0, "\r\n=== motor_rtos phase 3 ===\r\n");
#if BENCH_TEST
    SEGGER_RTT_WriteString(0, "BENCH TEST: vibration is a test signal\r\n");
#endif

#if SYSVIEW_ENABLE
    /* SystemView snapshot recording on RTT channel 1 (same method as the q1 lab):
       the CPU cycle counter is the timestamp, the buffer fills once from boot
       and then drops events, so a debugger dump of it is a clean timeline. */
    {
        static uint8_t svRecordBuf[SYSVIEW_BUF_BYTES];
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
        SEGGER_SYSVIEW_Conf();
        SEGGER_RTT_ConfigUpBuffer(1, "SysView", svRecordBuf, sizeof svRecordBuf, SEGGER_RTT_MODE_NO_BLOCK_SKIP);
        /* SEGGER_SYSVIEW_Start() is called from vWdgTask: it reads the tick count with a
           FromISR call, which asserts if used before the scheduler has started. */
    }
#endif

    /* Stop the watchdog while the debugger halts the CPU. */
    __HAL_DBGMCU_FREEZE_IWDG();

    /* Interrupts that wake tasks must not be above the FreeRTOS syscall limit. */
    HAL_NVIC_SetPriority(EXTI1_IRQn, APP_IRQ_PRIORITY, 0);
    HAL_NVIC_DisableIRQ(EXTI1_IRQn);      /* enabled by the vibration task */
    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, APP_IRQ_PRIORITY, 0);
    HAL_NVIC_SetPriority(USART2_IRQn, APP_IRQ_PRIORITY, 0);

    /* Board accelerometer (LIS3DSH) off the SPI1 bus; ADXL345 deselected. */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ADXL345_CS_PORT, ADXL345_CS_PIN, GPIO_PIN_SET);
    HAL_Delay(10);

    ADXL345_SPI_ReadRegisters(ADXL345_REG_DEVID, &id, 1);
    SEGGER_RTT_printf(0, "ADXL345 ID = 0x%x (expect 0xe5)\r\n", id);
    adxl_ok = (ADXL345_Init() == HAL_OK) && (ADXL345_ConfigFifoStream(VIB_WATERMARK) == HAL_OK);
    SEGGER_RTT_WriteString(0, adxl_ok ? "ADXL345 FIFO stream at 1600 Hz\r\n"
                                      : "ADXL345 FAILED: check wiring\r\n");
}

static void create(TaskFunction_t fn, const char *nm, uint16_t stack, UBaseType_t prio, TaskHandle_t *h)
{
    if (xTaskCreate(fn, nm, stack, NULL, prio, h) != pdPASS)
    {
        SEGGER_RTT_printf(0, "xTaskCreate(%s) failed: heap too small\r\n", nm);
        Error_Handler();
    }
}

void App_CreateTasks(void)
{
    qTemp = xQueueCreate(16, sizeof(float));
    qDisp = xQueueCreate(1, sizeof(FeatureVector));
    qLog  = xQueueCreate(4, sizeof(FeatureVector));
    if (!qTemp || !qDisp || !qLog) Error_Handler();

    /* Consumers first, so their handles exist before producers notify them. */
    create(vFeatTask, "feat", STACK_FEAT, PRIO_FEAT, &hFeat);
    create(vLogTask,  "log",  STACK_LOG,  PRIO_LOG,  &hLog);
    create(vDispTask, "disp", STACK_DISP, PRIO_DISP, &hDisp);
    create(vWdgTask,  "wdg",  STACK_WDG,  PRIO_WDG,  &hWdg);
    create(vTempTask, "temp", STACK_TEMP, PRIO_TEMP, &hTemp);
    create(vCurTask,  "cur",  STACK_CUR,  PRIO_CUR,  &hCur);
    create(vVibTask,  "vib",  STACK_VIB,  PRIO_VIB,  &hVib);
}

/* Called by FreeRTOS when configCHECK_FOR_STACK_OVERFLOW detects an overflow. */
void App_StackOverflow(const char *task_name)
{
    SEGGER_RTT_printf(0, "STACK OVERFLOW in %s\r\n", task_name);
    Error_Handler();
}
