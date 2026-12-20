#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * One place for the timing, priority and stack numbers of the motor monitor.
 * Priorities follow rate monotonic order (shorter period = higher priority).
 * Stack sizes are in WORDS (4 bytes each), as xTaskCreate expects.
 */

/* ---- Bench test ---------------------------------------------------------
   1: no sensors needed. The vibration task makes a known test signal
   (Z = 1 g + 0.3 g at 25 Hz + 0.1 g at 300 Hz) and every CSV line is also
   printed on RTT. 0: normal firmware with the real ADXL345. */
#define BENCH_TEST           0

/* ---- Sampling ---------------------------------------------------------- */
#define VIB_FS_HZ            1600.0f    /* ADXL345 output data rate          */
#define VIB_WATERMARK        16u        /* FIFO interrupt every 16 samples   */
#define VIB_WINDOW           1024u      /* 1024 / 1600 Hz = 0.64 s window    */
#define VIB_G_PER_LSB        0.0039f    /* full resolution: 3.9 mg/LSB       */

#define CUR_FS_HZ            2000.0f    /* TIM2 TRGO triggers ADC1           */
#define CUR_DMA_LEN          256u       /* circular buffer, IRQ every 128    */
#define CUR_WINDOW           1280u      /* 1280 / 2000 Hz = 0.64 s window    */
#define CUR_AMPS_PER_VOLT    30.0f      /* SCT-013-030: 30 A per 1 V RMS     */

#define TEMP_PERIOD_MS       100u
#define TEMP_AVG_SAMPLES     16u

#define ADC_VREF             3.3f
#define ADC_FULL_SCALE       4095.0f

/* ---- Task priorities (idle = 0) ---------------------------------------- */
#define PRIO_VIB             6   /* 10 ms  */
#define PRIO_CUR             5   /* 64 ms  */
#define PRIO_TEMP            4   /* 100 ms */
#define PRIO_DISP            3   /* 500 ms */
#define PRIO_WDG             3   /* 500 ms */
#define PRIO_FEAT            2   /* 640 ms */
#define PRIO_LOG             1   /* 640 ms, after features                 */

/* ---- Stacks (words) ----------------------------------------------------- */
#define STACK_VIB            384
#define STACK_CUR            256
#define STACK_TEMP           256
#define STACK_DISP           512
#define STACK_WDG            384
#define STACK_FEAT           512
#define STACK_LOG            512

/* ---- Periods ------------------------------------------------------------ */
#define DISP_PERIOD_MS       500u
#define WDG_PERIOD_MS        500u
#define WDG_CHECK_EVERY      4u          /* check health every 2 s           */

/* Interrupts that call FromISR functions must have a numeric priority of at
   least configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5). */
#define APP_IRQ_PRIORITY     5

#endif
