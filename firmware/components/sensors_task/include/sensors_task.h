#pragma once

/* Task settings are kept next to the task implementation. */
#define SENSORS_TASK_NAME  "sensors"  /* Name shown in FreeRTOS/monitor reports. */
#define SENSORS_TASK_PRIO  4          /* Higher number = higher priority. */
#define SENSORS_TASK_CORE  0          /* CPU core the task is pinned to. */
#define SENSORS_TASK_STACK 3072       /* Stack size in bytes. */
#define SENSORS_PERIOD_MS  2000       /* Time between sensor readings. */

/* FreeRTOS task entry point: initialises the sensors and reads them forever. */
void sensors_task(void *pvParameters);
