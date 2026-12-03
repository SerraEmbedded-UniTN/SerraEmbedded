/*
 * monitor_task.c
 *
 * Prints a short health report every MONITOR_REPORT_MS:
 *   - uptime, free heap, number of processed samples;
 *   - one line per task with its core, priority and minimum free stack.
 *
 * It is pinned to core 0 and has the lowest priority.
 */

#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_system.h"

#include "app_common.h"
#include "app_log.h"
#include "monitor_task.h"

static const char *TAG = "monitor";

void monitor_task(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_wake = xTaskGetTickCount();

    APP_LOGI(TAG, "started: core=%d prio=%d",
             (int)xPortGetCoreID(), (int)uxTaskPriorityGet(NULL));

    while (true) {
        /* Wait before the first report so the numbers are meaningful. */
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(MONITOR_REPORT_MS));

        uint32_t uptime_s = (uint32_t)(((uint64_t)xTaskGetTickCount() *
                                        portTICK_PERIOD_MS) / 1000U);

        APP_LOGI(TAG, "up=%" PRIu32 "s heap=%" PRIu32 " done=%d last=%d",
                 uptime_s,
                 esp_get_free_heap_size(),
                 app_common_get_processed(),
                 app_common_get_last_value());

        for (int i = 0; i < APP_TASK_COUNT; i++) {
            app_task_desc_t *task = &g_app_tasks[i];

            if (task->handle == NULL) {
                continue;
            }

            UBaseType_t free_stack = uxTaskGetStackHighWaterMark(task->handle);
            BaseType_t core = xTaskGetCoreID(task->handle);

            APP_LOGI(TAG, "%-7s c=%d p=%u free=%u/%" PRIu32,
                     task->name,
                     (int)core,
                     (unsigned)uxTaskPriorityGet(task->handle),
                     (unsigned)free_stack,
                     task->stack_bytes);
        }
    }
}
