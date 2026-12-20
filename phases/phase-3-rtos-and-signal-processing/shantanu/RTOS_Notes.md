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

---

## Day 3: Queues

### 1. Why do I need queues

Tasks often need to send data to each other. Example: one task reads a sensor, another task shows the value on the display. The simple way is a global variable, but that has problems:

- the reader does not know when new data has arrived, so it has to keep checking (wastes CPU)
- if the writer is halfway through updating the variable and a switch happens, the reader may see half-old, half-new data
- no way to buffer, so if the writer is faster, values get overwritten and lost

A **queue** solves all three. It is a FIFO buffer (first in, first out) managed by the kernel, and tasks can **block** on it, meaning they sleep until data arrives.

### 2. How a queue works

- A queue has a fixed **length** (max number of items) and a fixed **item size** (in bytes). Both are decided when it is created.
- Items are **copied** into the queue (by value), not referenced. So after sending, the sender can reuse or change its own variable safely.
- Data comes out in the same order it went in.

Creating:

```c
QueueHandle_t xQueue;

xQueue = xQueueCreate(5, sizeof(int));   // 5 items, each the size of an int
if (xQueue == NULL) {
    // not enough heap memory
}
```

### 3. Sending and receiving

```c
int value = 42;

// send: wait up to 100 ms if the queue is full
if (xQueueSend(xQueue, &value, pdMS_TO_TICKS(100)) != pdPASS) {
    // queue stayed full for 100 ms, data not sent
}

// receive: wait forever until something arrives
int rx;
if (xQueueReceive(xQueue, &rx, portMAX_DELAY) == pdPASS) {
    // rx now has the data
}
```

Points to remember:

- The 2nd argument is always a **pointer** to the data, because the kernel copies from or into that address.
- The 3rd argument is the **block time** (timeout) in ticks. `0` means don't wait at all. `portMAX_DELAY` means wait forever (this needs `INCLUDE_vTaskSuspend` set to 1 in FreeRTOSConfig.h).
- `xQueueSend` is the same as `xQueueSendToBack`. There is also `xQueueSendToFront` which puts the item at the head, so it is read next. Useful for urgent messages.
- `xQueuePeek` reads the item **without removing** it.
- `uxQueueMessagesWaiting(xQueue)` tells how many items are inside right now.

### 4. What happens when blocking

Receiver side:

- Queue empty and block time > 0: the task goes from Running to **Blocked**. It uses no CPU.
- When another task (or ISR) sends data, the receiver moves to Ready. If its priority is higher than the running task, it preempts right away.
- If the timeout ends first, it goes to Ready anyway and `xQueueReceive` returns a failure. So I always check the return value.

Sender side works the same way but when the queue is **full**.

If several tasks are blocked on the same queue, the one with the **highest priority** is unblocked first. If they have equal priority, the one that has waited the **longest** goes first.

### 5. Sending structures

Usually one number is not enough. I can send a struct so one message carries everything.

```c
typedef struct {
    uint8_t  sensor_id;
    int32_t  value;
    uint32_t timestamp;
} SensorMsg_t;

QueueHandle_t xSensorQueue;

void vSensorTask(void *p) {
    SensorMsg_t msg;
    for (;;) {
        msg.sensor_id = 1;
        msg.value     = read_temperature();
        msg.timestamp = xTaskGetTickCount();
        xQueueSend(xSensorQueue, &msg, 0);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void vDisplayTask(void *p) {
    SensorMsg_t rx;
    for (;;) {
        if (xQueueReceive(xSensorQueue, &rx, portMAX_DELAY) == pdPASS) {
            show_on_display(rx.sensor_id, rx.value);
        }
    }
}

// in main
xSensorQueue = xQueueCreate(8, sizeof(SensorMsg_t));
```

Here `vDisplayTask` sleeps the whole time and wakes up only when a message comes. No polling at all.

### 6. Sending pointers (be careful)

If the data is big (like a 1 KB buffer), copying it into the queue is slow. Then I can send a **pointer** to the buffer instead. The queue item size would be `sizeof(char *)`.

But this is dangerous:

- the buffer must stay valid until the receiver finishes using it, so never send a pointer to a local variable (it disappears when the function returns)
- both tasks must agree about who owns the buffer and who frees it

### 7. Many senders, one receiver

A very common design. Several tasks send into one queue, and a single task receives and handles everything. For example, three tasks send log messages and one "logger" task writes them to UART. This also removes the need for a mutex on the UART, because only one task ever touches it.

If the receiver needs to know who sent the message, put a `sender_id` field in the struct.

### 8. Using a queue from an ISR

Inside an interrupt I must use the **FromISR** version. The normal one is not safe there and must never block.

```c
void UART_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uint8_t ch = UART->DATA;

    xQueueSendFromISR(xRxQueue, &ch, &xHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

- There is no block time argument. If the queue is full the send just fails.
- `xHigherPriorityTaskWoken` becomes `pdTRUE` if sending woke up a task with higher priority than the one that was interrupted. Then `portYIELD_FROM_ISR` makes the switch happen as soon as the ISR exits, so the woken task runs immediately and not after the next tick.

### 9. Example: tracing a producer and consumer

Producer: priority 1, sends one item every 100 ms.
Consumer: priority 2, blocks on `xQueueReceive` with `portMAX_DELAY`. Queue length 3.

- t = 0: scheduler starts. Consumer (prio 2) runs first, finds the queue empty and blocks.
- Producer runs, sends item 1. This wakes the consumer (higher priority), so the consumer **preempts the producer** immediately, reads the item, processes it, and blocks again.
- Producer continues, then goes to `vTaskDelay(100)`.
- Idle task runs for the rest of the 100 ms.
- Repeat.

Now what if the consumer's priority is **lower** than the producer? The producer is never preempted, so it keeps sending. If it sends faster than the consumer can read, the queue fills up. After that, `xQueueSend` blocks (or fails if the timeout is 0). That is how a full queue slows down a fast producer.

### 10. Common mistakes

- Passing the value instead of its address: `xQueueSend(q, value, ...)` (wrong) vs `xQueueSend(q, &value, ...)` (correct)
- Wrong item size when creating the queue, which corrupts memory
- Not checking the return value of send and receive
- Using `xQueueSend` inside an ISR
- Sending a pointer to a stack variable
- Making the queue too small, so data gets dropped

### Day 3 summary

- Queue = kernel-managed FIFO, passes data by **copy**
- Create with length and item size
- Send and receive can block with a timeout, so tasks don't need to poll
- Highest priority waiting task is served first
- Use structs to send multiple values, be careful when sending pointers
- In an ISR use `FromISR` functions and `portYIELD_FROM_ISR`

---

## Day 4: Semaphores and Mutexes

### 1. The problem: race condition

Look at this line:

```c
counter++;
```

It looks like one step but in assembly it is three:

1. load `counter` from memory into a register
2. add 1
3. store the register back to memory

Say `counter = 5`. Task A loads 5. Before it stores, a context switch happens. Task B loads 5, adds 1, stores 6. Back to A, which still has the old 5 in its register, adds 1 and stores 6. Two increments happened but the counter went up by only 1. This is a **race condition**.

The part of code that touches shared data is called the **critical section**. Only one task should be inside it at a time. This is called **mutual exclusion**.

### 2. Ways to protect a critical section

1. **Disable interrupts**: `taskENTER_CRITICAL()` and `taskEXIT_CRITICAL()`. Works, but it blocks everything including real interrupts, so only use it for a very short piece of code (a few instructions).
2. **Suspend the scheduler**: `vTaskSuspendAll()` and `xTaskResumeAll()`. Interrupts still work but no task switch happens. Also should be short.
3. **Mutex**: the proper way for most cases. Other tasks just block while waiting, and the rest of the system keeps running normally.

### 3. What is a semaphore

A semaphore is a kernel object that works like a counter, with two operations:

- **Take** (wait, P): if the count is > 0, decrease it and continue. If it is 0, the task **blocks** until someone gives.
- **Give** (signal, V): increase the count. If a task is blocked waiting, it wakes up.

In FreeRTOS, semaphores are built on top of the same code as queues. A semaphore is basically a queue that holds no data, only a count.

### 4. Binary semaphore

The count is either 0 or 1. Main use: **signaling** or synchronization. One task (or an ISR) says "something happened" and another task waits for that.

```c
SemaphoreHandle_t xSem;

void vWaiterTask(void *p) {
    for (;;) {
        xSemaphoreTake(xSem, portMAX_DELAY);   // sleeps here
        handle_event();
    }
}

void vSignalTask(void *p) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        xSemaphoreGive(xSem);                  // wakes up the waiter
    }
}

// in main
xSem = xSemaphoreCreateBinary();
```

Important: `xSemaphoreCreateBinary()` creates the semaphore **empty** (count = 0). So the first Take will block until somebody Gives. This is the right thing for signaling.

Typical use with an interrupt (deferred interrupt processing):

```c
void EXTI_IRQHandler(void)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(xSem, &woken);
    portYIELD_FROM_ISR(woken);
}
```

The ISR just gives the semaphore (very fast) and the long processing is done in the task. That keeps the interrupt short.

### 5. Counting semaphore

The count can go up to a maximum value I choose.

```c
xSem = xSemaphoreCreateCounting(10, 0);   // max 10, starting at 0
```

Two main uses:

1. **Counting events**: each event does a Give, the task does a Take for each one. If 3 events happen quickly, the count is 3 and the task will process all 3 without missing any. (A binary semaphore would remember only one.)
2. **Managing a pool of resources**: say there are 3 identical buffers. Create the semaphore with max 3, initial 3. Each task Takes before using a buffer and Gives when done. The 4th task has to wait until one is free.

### 6. Mutex

A mutex is a special semaphore for **protecting a shared resource**.

```c
SemaphoreHandle_t xMutex;

xMutex = xSemaphoreCreateMutex();   // created AVAILABLE (value 1)

void vTask(void *p) {
    for (;;) {
        if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            uart_send("hello\r\n");     // critical section
            xSemaphoreGive(xMutex);
        } else {
            // could not get the mutex in 200 ms
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

Rules:

- A mutex starts **available** (the opposite of a binary semaphore created with `CreateBinary`).
- The task that Takes it must be the one that Gives it back. This is called **ownership**.
- It has **priority inheritance**: if a high priority task waits for a mutex held by a low priority task, the low one is temporarily boosted. I'll study this properly on Day 5.
- Do **not** use a mutex in an ISR. An ISR is not a task, so it can't own anything or block.

### 7. Binary semaphore vs mutex

- Binary semaphore: for **signaling** between tasks or from an ISR. No owner. No priority inheritance. One side only Gives and the other side only Takes.
- Mutex: for **locking** a resource. Has an owner. Has priority inheritance. The same task does Take and Give.

Easy way to remember: semaphore = "event happened", mutex = "keep out, I'm using it".

I should not use a binary semaphore to protect a shared resource if priorities matter, because it has no priority inheritance.

### 8. Recursive mutex

If a task Takes a normal mutex and then tries to Take it **again** (for example a function that locks the mutex calls another function that also locks it), it blocks forever on itself, which is a deadlock.

A **recursive mutex** fixes this. The same task can Take it multiple times, but it must Give the same number of times.

```c
xMutex = xSemaphoreCreateRecursiveMutex();

xSemaphoreTakeRecursive(xMutex, portMAX_DELAY);
xSemaphoreTakeRecursive(xMutex, portMAX_DELAY);   // fine, same task
xSemaphoreGiveRecursive(xMutex);
xSemaphoreGiveRecursive(xMutex);                  // now it is really free
```

Needs `configUSE_RECURSIVE_MUTEXES = 1`.

### 9. Example: fixing the counter

```c
volatile int counter = 0;
SemaphoreHandle_t xCounterMutex;

void vIncTask(void *p) {
    for (;;) {
        xSemaphoreTake(xCounterMutex, portMAX_DELAY);
        counter++;
        xSemaphoreGive(xCounterMutex);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

Now only one task can be inside `counter++` at a time. If task B tries to Take while A is inside, B blocks. When A gives, B wakes up.

### 10. Tracing a mutex

Task H (prio 2) and Task L (prio 1) both use the UART with one mutex.

- L starts, takes the mutex, begins sending a long string.
- H's delay ends, H becomes Ready and preempts L (higher priority).
- H tries to take the mutex, but L holds it, so H **blocks**.
- L runs again, finishes sending, and gives the mutex.
- Giving the mutex wakes H, which has higher priority, so H preempts L immediately and takes the mutex.
- H sends its data and gives the mutex back. L continues.

So H had to wait for L here. That waiting is normal. The problem comes when a **third** task of medium priority gets in the middle, and that is priority inversion (Day 5).

### 11. Common mistakes

- Forgetting to Give the mutex, especially on an early `return` or error path, so every other task blocks forever
- Giving a mutex from a different task than the one that took it
- Taking a mutex inside an ISR
- Using `portMAX_DELAY` everywhere, so one bug freezes the whole system. A timeout lets the task detect a problem.
- Holding a mutex while doing a long delay or a blocking call
- Creating the semaphore but never initialising it (checking for `NULL` after create is a good habit)
- Using `CreateBinary` for a lock and forgetting that it starts empty, so the first Take blocks forever

### Day 4 summary

- Race condition happens when a read-modify-write like `counter++` is interrupted
- Critical section needs mutual exclusion
- Binary semaphore: signaling, starts empty
- Counting semaphore: counts events or manages N resources
- Mutex: protects resources, starts available, has an owner, has priority inheritance
- Recursive mutex lets the same task lock multiple times
- Always Give what was Taken, and prefer timeouts over waiting forever

---

## Doubts / To revise

- What exactly happens if two tasks of the same priority and one of them blocks in the middle of its time slice?
- Look at the actual PendSV assembly code in the FreeRTOS port file
- Try the producer-consumer example and the mutex example on a real board or in the FreeRTOS simulator
- Why does a queue copy data instead of using a reference, and when is that a problem?
- Next topics: priority inversion, deadlock, interrupts and timers
