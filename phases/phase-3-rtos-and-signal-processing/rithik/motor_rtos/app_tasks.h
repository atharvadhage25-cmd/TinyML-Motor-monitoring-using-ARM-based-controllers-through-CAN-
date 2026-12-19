#ifndef APP_TASKS_H
#define APP_TASKS_H

/* Call in main.c, USER CODE BEGIN 2 (after the CubeMX init, before the scheduler). */
void App_Init(void);

/* Call in main.c, USER CODE BEGIN RTOS_THREADS (before osKernelStart). */
void App_CreateTasks(void);

#endif
