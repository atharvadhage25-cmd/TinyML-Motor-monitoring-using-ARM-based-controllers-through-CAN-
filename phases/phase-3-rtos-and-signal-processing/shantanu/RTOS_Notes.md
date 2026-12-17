# RTOS Notes

Using FreeRTOS for all examples.

---

## Day 1: What is an RTOS and how Tasks work

### 1. What is an RTOS

RTOS stands for Real-Time Operating System. It is an OS made so that a job gets done within a fixed amount of time, every single time. The important word is **predictable**, not fast.

Example: an airbag controller. If it takes 2 ms to respond every time, that is fine. If it takes 1 ms usually but 50 ms once in a while, that is a disaster.

Types:

- Hard real-time: missing a deadline = system failure (airbag, pacemaker, ABS)
- Soft real-time: missing a deadline = just lower quality (video call, music player)

### 2. Why not just use a while(1) loop?

Bare-metal "super loop" code looks like this:

```c
while (1) {
    read_sensor();
    update_display();
    check_button();
}
```

Problems I can see with this:

- If `update_display()` takes 200 ms, `check_button()` only runs every 200 ms and a quick press can be missed.
- Every function has to wait for the one before it.
- Adding new features makes the timing of everything else worse.

With an RTOS, each job becomes its own **task**. The OS switches between them so it feels like they run at the same time (on a single core it is really very fast switching).

### 3. What is a task

A task is just a C function that runs in an infinite loop. But the RTOS gives it:

- its own **stack** (for local variables and function calls)
- its own **priority** (a number, higher number = more important in FreeRTOS)
- its own **state**

```c
void vBlinkTask(void *pvParameters)
{
    for (;;) {
        toggle_led();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

Things to remember:

- A task function should **never return**. If it needs to end, it must delete itself with `vTaskDelete(NULL)`.
- `vTaskDelay()` puts the task to sleep so other tasks can use the CPU. If I used a for-loop delay instead, the CPU would be wasted and lower priority tasks would never run.

### 4. Creating a task

```c
xTaskCreate(
    vBlinkTask,     // function
    "Blink",        // name (only for debugging)
    128,            // stack size (in words, NOT bytes)
    NULL,           // parameter passed to the task
    1,              // priority
    NULL            // handle (can be NULL if not needed)
);

vTaskStartScheduler();   // this starts everything
```

- Stack size is in **words**. On a 32-bit ARM chip, 1 word = 4 bytes, so 128 words = 512 bytes.
- `vTaskStartScheduler()` never returns if everything went fine. If it returns, it usually means there was not enough heap memory.
- The handle is useful when I want to suspend, resume, delete, or change the priority of the task later.

### 5. TCB (Task Control Block)

For every task, the kernel keeps a structure called the TCB. It holds the info the kernel needs to manage the task:

- task name
- priority
- pointer to the top of the task's stack
- pointer to the start of the stack (used for overflow checking)
- list items that link the TCB into the state lists (ready list, blocked list etc.)

When a task is switched out, its CPU registers are pushed onto its own stack, and the stack pointer is saved in the TCB. That is how the task can continue later exactly where it stopped.

### 6. Task states

A task is always in one of these 4 states.

1. **Running**: it is using the CPU right now. Only one task can be Running on a single core.
2. **Ready**: it could run, but a higher (or equal) priority task has the CPU.
3. **Blocked**: it is waiting for something, like a delay to finish or data to arrive. A blocked task uses no CPU time.
4. **Suspended**: it was manually stopped using `vTaskSuspend()`. It does not come back until someone calls `vTaskResume()`.

How tasks move between states:

- Ready -> Running: the scheduler picks it because it is the highest priority ready task.
- Running -> Blocked: the task calls something like `vTaskDelay()` or waits on a queue.
- Blocked -> Ready: the delay time is over or the thing it was waiting for happened.
- Running -> Ready: a higher priority task became ready and took the CPU (this is called preemption).
- Any state -> Suspended: `vTaskSuspend()`.
- Suspended -> Ready: `vTaskResume()`.

Note to self: Blocked is different from Suspended. Blocked ends automatically (timeout or event). Suspended only ends when I resume it manually.

### 7. The Idle task

FreeRTOS automatically creates an **Idle task** with the lowest priority (0) when the scheduler starts. It runs when no other task is Ready. It also cleans up memory of deleted tasks. There is an optional idle hook function where I can put low-power sleep code.

### 8. Example: two tasks with different priorities

```c
void vTaskA(void *p) {
    for (;;) {
        printf("Task A\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void vTaskB(void *p) {
    for (;;) {
        printf("Task B\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void) {
    xTaskCreate(vTaskA, "A", 128, NULL, 1, NULL);
    xTaskCreate(vTaskB, "B", 128, NULL, 2, NULL);
    vTaskStartScheduler();
    for (;;);
}
```

What happens: B has higher priority so it runs first, prints, then blocks for 500 ms. Now A gets the CPU, prints, and blocks for 1000 ms. Both are blocked, so the Idle task runs. After 500 ms B wakes up, and so on. B prints twice for every one print of A.

### Day 1 summary

- RTOS = predictable timing
- Task = infinite loop + own stack + own priority
- TCB stores the task's info
- 4 states: Running, Ready, Blocked, Suspended
- Idle task runs when nothing else can

---

## Day 2: Scheduling and Context Switching

### 1. What does the scheduler do

The scheduler is the part of the kernel that decides **which Ready task gets the CPU next**. It runs whenever something changes, for example a tick happens, a task blocks, or a task becomes ready.

### 2. The system tick

The kernel uses a hardware timer that fires at a fixed rate. This is the **tick interrupt**. In FreeRTOS the rate is set by `configTICK_RATE_HZ`. A common value is 1000 Hz, so one tick = 1 ms.

On every tick the kernel:

- increments the tick count
- checks if any blocked task's delay has finished and moves it to Ready
- checks if a context switch is needed

This is why `vTaskDelay(pdMS_TO_TICKS(500))` works. It is converted to a number of ticks (500 ticks at 1000 Hz).

On ARM Cortex-M the tick comes from the **SysTick** timer.

### 3. Fixed priority preemptive scheduling

This is the default in FreeRTOS. The rule is simple:

> The highest priority Ready task always runs.

- **Preemptive**: if a higher priority task becomes Ready, it takes the CPU immediately from the running one. The lower task does not get to finish first.
- **Fixed priority**: the kernel never changes the priorities by itself. I decide them when I create the tasks.

Example: Task H (priority 3) is blocked on a delay. Task L (priority 1) is running. When H's delay ends on the tick, H goes to Ready, and since 3 > 1 the kernel switches to H straight away. L goes back to Ready.

### 4. Round robin (time slicing)

What if two tasks have the **same** priority? Then the kernel shares the CPU between them, giving each one a tick period in turn. This is time slicing.

- Task X (prio 1) and Task Y (prio 1), both always ready
- Tick 1: X runs, Tick 2: Y runs, Tick 3: X runs, and so on

It can be turned off using `configUSE_TIME_SLICING = 0`.

Important: a lower priority task never gets the CPU while a higher priority task is Ready. Round robin only works between equal priorities.

### 5. Starvation

If a high priority task never blocks (for example it has a busy loop with no delay), then every lower priority task starves and never runs. So a high priority task should do its work quickly and then block (delay, or wait for an event).

### 6. Cooperative scheduling (just to know)

Set `configUSE_PREEMPTION = 0`. Now a task keeps the CPU until it blocks or calls `taskYIELD()` itself. It is simpler because there is less chance of two tasks messing with the same data, but it is less responsive. Most projects use preemptive.

### 7. Context switching in detail

A context switch means stopping one task and starting another. The "context" is the state of the CPU for that task: registers, program counter, stack pointer.

Steps when switching from Task A to Task B:

1. An interrupt happens (the tick) or a task calls yield.
2. The CPU registers of A are saved onto **A's stack**.
3. A's stack pointer is stored in **A's TCB**.
4. The scheduler picks the next task to run (say B).
5. B's stack pointer is loaded from **B's TCB**.
6. B's registers are restored from B's stack.
7. The CPU continues running B from where B stopped earlier.

B has no idea it was ever paused. That is the whole trick.

### 8. How it works on ARM Cortex-M

- **SysTick** gives the tick interrupt.
- The tick handler does not switch directly. It only sets a pending flag for **PendSV**.
- **PendSV** is an exception set to the **lowest interrupt priority**, and the actual context switch is done inside it.
- The reason for this is that the switch happens only after all the other real interrupts have finished. So a context switch never delays an important hardware interrupt.
- Cortex-M saves part of the registers by hardware automatically when an exception occurs. The remaining ones (R4 to R11) are pushed by the PendSV handler code.

### 9. Cost of context switching

A switch takes some CPU time (a few microseconds on a typical MCU) and nothing useful is done in that time. So:

- don't create unnecessarily many tasks
- don't make a task wake up every 1 ms if it only needs to check something once a second
- a 1 ms tick is common, but a faster tick means more overhead

### 10. Example: tracing the scheduler

Three tasks:

- Task H: priority 3, runs 1 ms of work, then `vTaskDelay(10 ms)`
- Task M: priority 2, runs 3 ms of work, then `vTaskDelay(10 ms)`
- Task L: priority 1, loops forever with no delay

Timeline:

- t = 0 ms: all three are Ready, so H runs (highest). It works 1 ms.
- t = 1 ms: H blocks. M is the highest Ready, so M runs for 3 ms.
- t = 4 ms: M blocks. Only L is Ready, so L runs.
- t = 10 ms: H's delay is over. H becomes Ready, preempts L immediately and runs.
- t = 11 ms: H blocks again. M is not ready yet (its delay ends at 14 ms), so L runs again.
- t = 14 ms: M wakes up, preempts L and runs for 3 ms.

So L only gets the CPU in the gaps. This pattern is how I can check any scheduling question: at every moment, pick the highest priority task that is Ready.

### Day 2 summary

- Scheduler picks the highest priority Ready task
- Tick (SysTick) drives the scheduler, usually every 1 ms
- Preemptive: higher priority takes over right away
- Same priority tasks share time (round robin)
- Context switch = save registers to the old stack, load from the new stack, done in PendSV
- A task that never blocks starves the lower priority tasks

---

## Doubts / To revise

- What exactly happens if two tasks of the same priority and one of them blocks in the middle of its time slice?
- Look at the actual PendSV assembly code in the FreeRTOS port file
- Next topics: queues, semaphores, mutex, priority inversion
