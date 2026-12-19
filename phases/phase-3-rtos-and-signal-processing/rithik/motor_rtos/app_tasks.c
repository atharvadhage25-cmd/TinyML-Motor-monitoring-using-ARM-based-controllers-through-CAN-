/*
 * Phase 3, part 1: RTOS skeleton for the motor monitor.
 *
 * - Seven tasks with rate monotonic priorities (shorter period = higher priority).
 * - The vibration task reads the ADXL345 every 10 ms.
 * - All other tasks are placeholders that only keep their period; their real
 *   work is added in part 2.
 * - The watchdog task (for now) prints a status report over SEGGER RTT once a
 *   second: how often each task ran and its free stack.
 */
#include <stdint.h>
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "SEGGER_RTT.h"
#include "adxl345.h"
#include "app_tasks.h"

enum { T_VIB, T_LOG, T_CUR, T_TEMP, T_DISP, T_WDG, T_FEAT, T_COUNT };

typedef struct
{
    const char     *name;
    uint32_t        period_ms;
    uint16_t        stack_words;   /* xTaskCreate counts the stack in WORDS (4 bytes) */
    UBaseType_t     priority;      /* bigger number = more urgent */
    TaskFunction_t  handler;
} AppTaskCfg;

static void vVibrationTask(void *pvParameters);
static void vPlaceholderTask(void *pvParameters);
static void vMonitorTask(void *pvParameters);

/* Rate monotonic order. Idle is priority 0. */
static const AppTaskCfg cfg[T_COUNT] =
{
    [T_VIB]  = { "vib",   10,  256, 6, vVibrationTask   },
    [T_LOG]  = { "log",   10,  512, 5, vPlaceholderTask },
    [T_CUR]  = { "cur",   64,  256, 4, vPlaceholderTask },
    [T_TEMP] = { "temp", 100,  256, 3, vPlaceholderTask },
    [T_DISP] = { "disp", 500,  512, 2, vPlaceholderTask },
    [T_WDG]  = { "wdg",  500,  512, 2, vMonitorTask     },
    [T_FEAT] = { "feat", 640, 1024, 1, vPlaceholderTask },
};

static TaskHandle_t       handle[T_COUNT];
static volatile uint32_t  runs[T_COUNT];      /* written by each task, read by the monitor */

static uint8_t            adxl_ok;
static volatile int16_t   vib_x, vib_y, vib_z;
static volatile uint32_t  vib_errors;

/* ------------------------------------------------------------------------- */

void App_Init(void)
{
    uint8_t id = 0;

    SEGGER_RTT_Init();
    SEGGER_RTT_WriteString(0, "\r\n=== motor_rtos part 1 ===\r\n");

    /* The Discovery's own accelerometer (LIS3DSH) shares SPI1.
       Its chip select PE3 must stay high so it keeps off the bus. */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);

    /* Hardware check: the ADXL345 must answer 0xE5. */
    HAL_GPIO_WritePin(ADXL345_CS_PORT, ADXL345_CS_PIN, GPIO_PIN_SET);
    HAL_Delay(10);
    ADXL345_SPI_ReadRegisters(ADXL345_REG_DEVID, &id, 1);
    SEGGER_RTT_printf(0, "ADXL345 ID = 0x%x (expect 0xe5)\r\n", id);

    adxl_ok = (ADXL345_Init() == HAL_OK);
    SEGGER_RTT_WriteString(0, adxl_ok ? "ADXL345 init OK\r\n"
                                      : "ADXL345 init FAILED: check wiring\r\n");
}

void App_CreateTasks(void)
{
    for (uint32_t i = 0; i < T_COUNT; i++)
    {
        BaseType_t ok = xTaskCreate(cfg[i].handler, cfg[i].name, cfg[i].stack_words,
                                    (void *)(uintptr_t)i,   /* each task gets its own index */
                                    cfg[i].priority, &handle[i]);
        if (ok != pdPASS)
        {
            /* The only reason creation fails: not enough FreeRTOS heap. */
            SEGGER_RTT_printf(0, "xTaskCreate(%s) failed: raise TOTAL_HEAP_SIZE\r\n", cfg[i].name);
            Error_Handler();
        }
    }
}

/* ------------------------------------------------------------------------- */

/* One handler shared by several tasks. The parameter tells each task who it is.
   'i' and 'last' are locals, so every task has its own copy on its own stack. */
static void vPlaceholderTask(void *pvParameters)
{
    uint32_t   i    = (uint32_t)(uintptr_t)pvParameters;
    TickType_t last = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(cfg[i].period_ms));
        runs[i]++;
        /* Part 2: the real work for this task goes here. */
    }
}

static void vVibrationTask(void *pvParameters)
{
    uint32_t     i    = (uint32_t)(uintptr_t)pvParameters;
    ADXL345_Data d;
    TickType_t   last = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(cfg[i].period_ms));

        if (adxl_ok && ADXL345_ReadXYZ(&d) == HAL_OK)
        {
            vib_x = d.x;
            vib_y = d.y;
            vib_z = d.z;
        }
        else
        {
            vib_errors++;
        }
        runs[i]++;
    }
}

/* Lowest-urgency report, once a second. Later this becomes the watchdog. */
static void vMonitorTask(void *pvParameters)
{
    uint32_t   i     = (uint32_t)(uintptr_t)pvParameters;
    uint32_t   prev[T_COUNT] = {0};
    TickType_t last  = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(cfg[i].period_ms));
        runs[i]++;

        if ((runs[i] % 2) != 0)   /* report every second run = every 1 s */
        {
            continue;
        }

        SEGGER_RTT_printf(0, "\r\nt=%u ms  x=%d y=%d z=%d (raw, 3.9 mg/LSB)  read errors=%u\r\n",
                          (unsigned)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                          (int)vib_x, (int)vib_y, (int)vib_z, (unsigned)vib_errors);

        for (uint32_t k = 0; k < T_COUNT; k++)
        {
            uint32_t now = runs[k];
            SEGGER_RTT_printf(0, "  %s  prio %u  runs/s %u  free stack %u words\r\n",
                              cfg[k].name, (unsigned)cfg[k].priority,
                              (unsigned)(now - prev[k]),
                              (unsigned)uxTaskGetStackHighWaterMark(handle[k]));
            prev[k] = now;
        }
    }
}
