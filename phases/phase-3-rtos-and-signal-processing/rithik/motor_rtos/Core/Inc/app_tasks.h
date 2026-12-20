#ifndef APP_TASKS_H
#define APP_TASKS_H

/* main.c, USER CODE BEGIN 2 (after the CubeMX init, before the scheduler). */
void App_Init(void);

/* main.c, USER CODE BEGIN RTOS_THREADS (before osKernelStart). */
void App_CreateTasks(void);

/* freertos.c, inside vApplicationStackOverflowHook. */
void App_StackOverflow(const char *task_name);

#endif
