/*
 * app_common.h
 *
 * Shared objects used by the demo tasks.
 *
 * There is only one queue and one mutex in this simpler version:
 *   - producer -> queue -> worker
 *   - worker and monitor share the "processed" counter through the mutex.
 */

#pragma once

#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "esp_err.h"

#define APP_QUEUE_LENGTH 5
#define APP_TASK_COUNT   4

/* A deliberately simple packet: an ID and an integer value. */
typedef struct {
    uint32_t id;
    int value;
} sensor_sample_t;

/* One entry per application task.  main.c fills this table and creates the
 * tasks; monitor_task uses it to print stack and priority information.
 */
typedef struct {
    const char *name;
    TaskFunction_t entry;
    uint32_t stack_bytes;
    UBaseType_t priority;
    BaseType_t core_id;
    TaskHandle_t handle;
} app_task_desc_t;

extern app_task_desc_t g_app_tasks[APP_TASK_COUNT];

/* Created by app_common_init() and used by the task components. */
extern QueueHandle_t g_sample_queue;
extern SemaphoreHandle_t g_state_mutex;

esp_err_t app_common_init(void);

/* Mutex-protected shared counters. */
void app_common_add_processed(int value);
int app_common_get_processed(void);
int app_common_get_last_value(void);
