#pragma once

#define MONITOR_TASK_NAME  "monitor"
#define MONITOR_TASK_PRIO  1
#define MONITOR_TASK_CORE  0
#define MONITOR_TASK_STACK 4096
#define MONITOR_REPORT_MS  15000

void monitor_task(void *pvParameters);
