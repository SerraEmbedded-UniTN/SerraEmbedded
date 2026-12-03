#pragma once

#define WORKER_TASK_NAME  "worker"
#define WORKER_TASK_PRIO  3
#define WORKER_TASK_CORE  1
#define WORKER_TASK_STACK 3584

void worker_task(void *pvParameters);
