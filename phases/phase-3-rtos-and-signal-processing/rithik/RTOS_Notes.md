# RTOS Notes: Rithik

Using FreeRTOS for all examples.

---

## 1. What is an RTOS and why we need one

A **real-time system** must give a correct result **on time**. Real-time means **predictable**, not merely fast.

With a single `while(1)` loop (a "super loop"), jobs run one after another. A microcontroller like the STM32F407 has **one core**, so only one job runs at a time. If one job is slow (for example an OLED update), everything else waits, and a sensor buffer can overflow and lose samples.

With an **RTOS** (real-time operating system), each job is a **task** with a priority. An urgent task interrupts a less urgent one, does its work and hands the CPU back.

Picture: the CPU is one cook, tasks are dishes, and the **scheduler** (the part of the kernel that picks the next task) always chooses the most urgent dish that is ready.

---

## 2. Tasks

- A **process** is a running program with its own memory. A **thread** is one path of execution that shares memory with other threads.
- A FreeRTOS **task** is like a thread. Tasks share globals, the heap and peripherals. Each has its own **stack**, **priority** and **TCB** (task control block: the kernel's record of the task).
- A **context switch** saves one task's registers and restores another's, so a paused task continues exactly where it stopped.
- A task is an infinite loop and never returns.

```c
void vVibrationTask(void *arg)
{
    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);  /* wait for the sensor interrupt */
        /* read the samples */
    }
}

xTaskCreate(vVibrationTask, "vib", 256, NULL, 4, &hVib);   /* stack: 256 words */
vTaskStartScheduler();
```

---

## 3. Task states

| State | Meaning | Leaves when |
|---|---|---|
| Running | Has the CPU (only one task at a time) | Preempted, blocks or is suspended |
| Ready | Could run, waiting for the CPU | The scheduler picks it |
| Blocked | Waiting for time or an event | The time passes, the event arrives, or a timeout ends |
| Suspended | Set aside by `vTaskSuspend` | Only `vTaskResume` |

```
                 scheduler picks it
        READY  ------------------->  RUNNING
          ^   <-------------------     |   |
          |        preempted           |   | vTaskSuspend
          |                            |   v
          |  time / event       wait   |  SUSPENDED
          +------ BLOCKED <------------+      |
          +---------- vTaskResume ------------+
```

- **Blocked vs Suspended: what can end the wait?** Time or an event gives Blocked. Only an explicit resume gives Suspended.
- `vTaskDelay(100)` gives **Blocked** (100 ticks, which is 100 ms at a 1 kHz tick).
- `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)` gives **Blocked**, even with no time limit, because an event ends it.
- Blocked is the same idea as the waiting state in the Embedded Operating Systems course.
- A Blocked or Suspended task becomes **Ready** first, never straight to Running.
- A task that loses the CPU to a more urgent one becomes **Ready**, not Blocked.
- A Blocked or Suspended task uses no CPU time.

---

## 4. Priorities and preemption

- In FreeRTOS a **bigger number means more urgent**.
- The scheduler always runs the **highest-priority Ready task**.
- When a more urgent task becomes Ready, it takes the CPU at once. This is **preemption**.

Example: Features (priority 2) is Running and Display (1) is Ready. An interrupt makes Vibration (4) Ready.

| Moment | Vibration (4) | Features (2) | Display (1) |
|---|---|---|---|
| Start | Blocked | Running | Blocked |
| Display becomes Ready | Blocked | Running | Ready |
| Vibration interrupt | Running | Ready | Ready |
| Vibration blocks again | Blocked | Running | Ready |
| Features finishes and blocks | Blocked | Blocked | Running |

- `configUSE_PREEMPTION 1` is preemptive. `0` is cooperative: a task keeps the CPU until it blocks, suspends or calls `taskYIELD()`.
- `configUSE_TIME_SLICING` makes tasks of **equal** priority take turns each tick. Preemption is about a **higher** priority taking over.
- An interrupt still runs in cooperative mode, but the task it wakes must wait until the running task gives up the CPU.
- Priority says how **urgent** a task is, not how important or how long it is.
- If task A calls `vTaskResume` on task B, B becomes Ready. If B has a higher priority it preempts A at once. If lower, it waits. If equal, A normally carries on.
- On Cortex-M a **smaller** number means a higher **interrupt** priority. Do not mix this up with task priorities.

---

## 5. Periods and delays

- **Period:** how often a job comes around.
- **Deadline:** the latest time it may finish.
- **Execution time (C):** how long it needs on the CPU.

| Code | Behaviour | Real period (5 ms of work) |
|---|---|---|
| `vTaskDelay(100)` | Waits 100 ms **after the work** | about 105 ms, drifts |
| `vTaskDelayUntil(&last, 100)` | Wakes 100 ms after the **previous wake time** | 100 ms |

```c
TickType_t last = xTaskGetTickCount();
for (;;)
{
    vTaskDelayUntil(&last, pdMS_TO_TICKS(100));
    /* do the periodic work */
}
```

- A task that does 20 ms of work and calls `vTaskDelay(100)` starts every **120 ms**. With `vTaskDelayUntil` it starts every **100 ms**.
- The work must fit inside the period. If it took 130 ms, `vTaskDelayUntil` could not keep a 100 ms rhythm.
- `vTaskDelayUntil` makes the task **Ready** at the wake time. A more urgent task can still make it wait.

---

## 6. Stacks

- Each task has its own stack for local variables, function-call details and saved registers.
- **`xTaskCreate` stack size is in words**, not bytes. On the STM32F407, 1 word = 4 bytes, so `512` = 2048 bytes = 2 KB.
- Keep large arrays `static` or global. `float bad[1024]` on the stack is 4 KB and can fill a 1024-word stack by itself.
- `uxTaskGetStackHighWaterMark()` returns the **smallest free stack ever seen**, in words. A value of 20 means only 80 bytes were ever spare: too risky, so make the stack bigger.
- `configCHECK_FOR_STACK_OVERFLOW` makes the kernel check for overflow and call a hook function.

---

## 7. Can every deadline be met?

**Utilization** U = sum of C / T over all tasks (T = period). U above 1 (100%) is impossible on one core.

**Rate monotonic (RM):** the **shorter the period, the higher the priority**. FreeRTOS does **not** apply this by itself. It only runs the highest-priority Ready task, so **we choose the priority numbers**.

**RM limit:** all deadlines are met if U <= n(2^(1/n) - 1)

| Tasks (n) | Limit |
|---|---|
| 1 | 100% |
| 2 | 82.8% |
| 3 | 78.0% |
| 7 | about 72.9% |
| many | about 69.3% |

Passing the limit proves the tasks are schedulable. Failing it proves **nothing**: it only means the quick test cannot decide. The test assumes deadline = period, independent tasks and RM priorities.

Example 1: A needs 2 ms every 10 ms, B 10 ms every 50 ms, C 30 ms every 100 ms. U = 0.2 + 0.2 + 0.3 = 70%, below 78%, so all three are safe.

**Response time:** R = C + sum over more urgent tasks of ceil(R / Tj) x Cj, repeated until R stops changing. It must be at most the deadline.

Example 2: A needs 4 ms every 10 ms, B needs 10 ms every 20 ms. U = 0.4 + 0.5 = **0.9**, above the two-task limit of 0.828, so the quick test cannot decide. Timeline with A as the more urgent task:

```
Time (ms)  0       4           10      14      18  20
           |AAAAAAA|BBBBBBBBBBB|AAAAAAA|BBBBBBB|---|
```

B is preempted at 10 and finishes at **18**, before its deadline of 20. The formula agrees: 10 + 4 + 4 = 18, because A arrives twice.

---

## Summary

- Real-time means predictable. One core runs one task at a time.
- States: Running, Ready, Blocked, Suspended. Blocked ends by time or event, Suspended only by resume. Both go to Ready first.
- Bigger priority number = more urgent. Preemption: a more urgent Ready task takes the CPU at once.
- `vTaskDelayUntil` keeps a fixed period, `vTaskDelay` drifts.
- Stack size is in words (1 word = 4 bytes). Check with the high-water mark.
- Utilization above 100% is impossible. RM limit passing proves it works, failing proves nothing. Use response time to decide.

---

## Doubts / To revise

- Interrupts and DMA, task notifications, queues, shared data
- Semaphores, mutex, priority inversion
