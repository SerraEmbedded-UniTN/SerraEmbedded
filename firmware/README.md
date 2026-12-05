# ESP32-S3 FreeRTOS Multitasking Demo

A small ESP-IDF template that shows how to structure a multitasking project with
FreeRTOS on the ESP32-S3. Each task is its own IDF component with its own
`CMakeLists.txt`, so the project is easy to extend.

The demo is intentionally simple:

- `sensor` produces a dummy value every 3 seconds.
- `worker` consumes it, doubles it, and updates a shared counter.
- `led` toggles a simulated LED every 3 seconds.
- `monitor` prints a short health report every 15 seconds.

All tasks run forever and are pinned to a specific core.

---

## Build and run

```bash
idf.py set-target esp32s3   # already configured in this checkout
idf.py build
idf.py -p COMx flash monitor
```

On Linux/macOS use `/dev/ttyUSB0` or `/dev/ttyACM0`. Exit the monitor with
`Ctrl+]`.

If you start from an old checkout with a stale `sdkconfig`, delete it so
`sdkconfig.defaults` is applied, or run `idf.py menuconfig`.

---

## Task layout

| Task      | Component                 | Core | Priority | Stack | Trigger |
|-----------|---------------------------|------|----------|-------|---------|
| `sensor`  | `components/sensor_task`  | 0    | 4        | 3072  | every 3 s |
| `worker`  | `components/worker_task`  | 1    | 3        | 3584  | sample queue |
| `led`     | `components/led_task`     | 1    | 2        | 2048  | every 3 s |
| `monitor` | `components/monitor_task` | 0    | 1        | 4096  | every 15 s |

Every task has a different priority and a different stack size. The settings live
in each task's own header, for example
[`components/sensor_task/include/sensor_task.h`](components/sensor_task/include/sensor_task.h).

### Data flow

```text
sensor_task (core 0) ── g_sample_queue ──► worker_task (core 1)
                                                │
                                                └── mutex ──► processed counter

monitor_task (core 0) reads the counter and prints a report.
led_task (core 1) runs independently.
```

---

## Project structure

```text
firmware/
├── CMakeLists.txt
├── sdkconfig.defaults
├── README.md
├── main/
│   ├── CMakeLists.txt
│   └── main.c                       Creates shared objects and tasks
└── components/
    ├── app_common/                  Shared queue, mutex, task table, log helper
    │   ├── CMakeLists.txt
    │   ├── app_common.c
    │   └── include/
    │       ├── app_common.h
    │       └── app_log.h
    ├── sensor_task/
    │   ├── CMakeLists.txt
    │   ├── sensor_task.c
    │   └── include/sensor_task.h
    ├── worker_task/
    │   ├── CMakeLists.txt
    │   ├── worker_task.c
    │   └── include/worker_task.h
    ├── led_task/
    │   ├── CMakeLists.txt
    │   ├── led_task.c
    │   └── include/led_task.h
    └── monitor_task/
        ├── CMakeLists.txt
        ├── monitor_task.c
        └── include/monitor_task.h
```

`app_common` is not a task. It exists so the task components do not duplicate the
queue, mutex and task-description definitions.

---

## Expected output

At boot:

```text
I (330) main: [c0] ESP32-S3 multitasking demo, IDF v5.5
I (330) main: [c0] cores=2 tick=100Hz heap=...
I (340) common: [c0] queue and mutex ready
I (350) sensor: [c0] started: core=0 prio=4
I (350) worker: [c1] started: core=1 prio=3
I (350) led: [c1] started: core=1 prio=2
I (360) monitor: [c0] started: core=0 prio=1
I (360) main: [c0] created 4 tasks
```

Then, roughly once every 3 seconds:

```text
I (3350) sensor: [c0] sent #1 val=10
I (3350) worker: [c1] got #1 val=10 -> 20
I (3350) led: [c1] LED ON
```

Every 15 seconds:

```text
I (15050) monitor: [c0] up=15s heap=... done=5 last=100
I (15050) monitor: [c0] sensor  c=0 p=4 free=2480/3072
I (15050) monitor: [c0] worker  c=1 p=3 free=3120/3584
I (15050) monitor: [c0] led     c=1 p=2 free=1690/2048
I (15050) monitor: [c0] monitor c=0 p=1 free=3560/4096
```

`free` is the stack high-water mark in bytes: the smallest amount of stack that
was ever free. If it gets close to zero, give that task a bigger stack.

The period values are defined in the task headers. Increase them if you want
even slower output.

---

## How it works

### app_main

`app_main()` is itself a FreeRTOS task created by the ESP-IDF startup code. It:

1. creates the queue and mutex with `app_common_init()`;
2. walks the `g_app_tasks[]` table and creates each task with
   `xTaskCreatePinnedToCore()`;
3. returns. The system deletes the main task; the four worker tasks keep running.

### Tasks and priorities

A task is a function with its own stack and program counter. A higher-priority
ready task preempts a lower-priority one. A task that blocks (for example in
`vTaskDelay()` or `xQueueReceive()`) consumes no CPU.

The monitor has priority 1 and still runs reliably because the other tasks spend
most of their time blocked.

### Core pinning

```c
xTaskCreatePinnedToCore(entry, name, stack_bytes, arg, priority, &handle, core_id);
```

- `core_id = 0` → only core 0
- `core_id = 1` → only core 1
- `core_id = tskNO_AFFINITY` → either core

The ESP32-S3 has two cores. Core 0 is normally shared with Wi-Fi/Bluetooth and
system work; core 1 is normally the application core. This demo pins tasks
explicitly so the log output is deterministic.

### Queues

`xQueueSend()` and `xQueueReceive()` copy fixed-size items into/out of a ring
buffer. `worker` blocks with `portMAX_DELAY` until a sample arrives, so it does
not poll. If the queue is full, `sensor` drops the sample and prints a warning.

### Mutex

`worker` writes the processed counter and `monitor` reads it. Both use the
mutex-protected functions in `app_common.c`. A mutex has an owner and priority
inheritance, which makes it the right primitive for protecting shared data.

`volatile` alone is not a synchronization mechanism.

### Stack sizes

On ESP-IDF the stack size passed to `xTaskCreate*()` is in **bytes**. This is
different from much of the vanilla FreeRTOS documentation, which talks about
"words".

Start with a generous stack, then use `uxTaskGetStackHighWaterMark()` to see how
much is really used. Logging and debug builds need more stack than release
builds.

### vTaskDelay vs vTaskDelayUntil

`vTaskDelay()` sleeps for a fixed time from the moment it is called. If the loop
body takes variable time, the period drifts.

`vTaskDelayUntil()` sleeps until an absolute wake time, so the period stays
stable. `sensor`, `led` and `monitor` use the appropriate delay for their needs.
(`led` uses plain `vTaskDelay` because it is a simple blink loop.)

### Logging

`APP_LOGI()`, `APP_LOGW()` and `APP_LOGE()` are thin wrappers around `ESP_LOG`.
They add the current core ID:

```text
I (3350) sensor: [c0] sent #1 val=10
```

Logging is convenient but not free: it uses CPU, UART bandwidth and stack. In a
real high-rate control loop, remove or lower the level of per-iteration logs.

---

## Adding another task component

1. Create `components/my_task/CMakeLists.txt`:

   ```cmake
   idf_component_register(
       SRCS "my_task.c"
       INCLUDE_DIRS "include"
       PRIV_REQUIRES app_common
   )
   ```

2. Create `components/my_task/include/my_task.h`:

   ```c
   #pragma once
   #define MY_TASK_NAME  "my"
   #define MY_TASK_PRIO  2
   #define MY_TASK_CORE  1
   #define MY_TASK_STACK 3072
   #define MY_TASK_MS    2000

   void my_task(void *pvParameters);
   ```

3. Implement `components/my_task/my_task.c` with an infinite loop and
   `vTaskDelayUntil()`.

4. Add an entry to `g_app_tasks[]` in `main/main.c` and increase
   `APP_TASK_COUNT` in `components/app_common/include/app_common.h`.

5. Add `my_task` to the `PRIV_REQUIRES` list in `main/CMakeLists.txt`.

The monitor task will automatically include the new task in its report.

---

## Optional real LED

By default the LED is simulated in the log. To drive a GPIO, edit
[`components/led_task/include/led_task.h`](components/led_task/include/led_task.h):

```c
#define APP_LED_GPIO  2   /* or your board's LED pin */
```

Check your board schematic first: many ESP32-S3 boards use a WS2812 addressable
LED instead of a plain GPIO LED.

---

## Common pitfalls

- `vTaskDelay(100)` means 100 **ticks**, not 100 ms. Use
  `vTaskDelay(pdMS_TO_TICKS(100))`.
- A task function must never return. Loop forever or call `vTaskDelete(NULL)`.
- The stack size is in bytes on ESP-IDF.
- Do not poll when a blocking queue/semaphore call is available.
- Do not call non-ISR FreeRTOS APIs from an interrupt; use the `...FromISR()`
  variants.
- A high-priority task that never blocks starves lower-priority tasks and can
  trigger the task watchdog.
- Protect shared variables with a mutex or a critical section, not `volatile`.
- Logging in a tight loop can cost more than the work you are measuring.

---

## Ideas to extend it

- Replace the fake sensor with an I2C/SPI/ADC driver.
- Add a button task and a counting semaphore.
- Add an event group for system status flags.
- Use a task notification to change the LED period at runtime.
- Add a second core workload and compare pinned vs `tskNO_AFFINITY`.
- Enable `CONFIG_FREERTOS_HZ=1000` for finer than 10 ms timing.
- Add `vTaskList()` / `vTaskGetRunTimeStats()` to the monitor for deeper
  scheduling analysis.
