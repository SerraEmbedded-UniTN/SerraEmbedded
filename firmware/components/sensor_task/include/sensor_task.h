#pragma once

/* Task settings are kept next to the task implementation. */
#define SENSOR_TASK_NAME  "sensor"
#define SENSOR_TASK_PRIO  4
#define SENSOR_TASK_CORE  0
#define SENSOR_TASK_STACK 3072
#define SENSOR_PERIOD_MS  3000

void sensor_task(void *pvParameters);
