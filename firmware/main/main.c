/*
 * main.c
 *
 * app_main() creates the shared RTOS objects and the four demo tasks.  Each
 * task lives in its own component under components/ with its own CMakeLists.txt.
 *
 * Task layout:
 *   sensor  -> core 0, priority 4, 3072 B : task that runs all the sensors
 *   worker  -> core 1, priority 3, 3584 B : consumer (dummy task)
 *   led     -> core 1, priority 2, 2048 B : blink (dummy task)
 *   monitor -> core 0, priority 1, 4096 B : health report (dummy task)
 *
 * When app_main() returns, the system deletes the main task.  The four worker
 * tasks are infinite loops, so the application keeps running.
 */

#include <inttypes.h>

#include "sdkconfig.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_chip_info.h"
#include "esp_idf_version.h"
#include "esp_system.h"

#include "app_common.h"
#include "app_log.h"
#include "led_task.h"
#include "monitor_task.h"
#include "sensors_task.h"
#include "worker_task.h"

static const char *TAG = "main";

app_task_desc_t g_app_tasks[APP_TASK_COUNT] = {
    {WORKER_TASK_NAME,  worker_task,  WORKER_TASK_STACK,  WORKER_TASK_PRIO,  WORKER_TASK_CORE,  NULL},
    {LED_TASK_NAME,     led_task,     LED_TASK_STACK,     LED_TASK_PRIO,     LED_TASK_CORE,     NULL},
    {MONITOR_TASK_NAME, monitor_task, MONITOR_TASK_STACK, MONITOR_TASK_PRIO, MONITOR_TASK_CORE, NULL},
    {SENSORS_TASK_NAME, sensors_task, SENSORS_TASK_STACK, SENSORS_TASK_PRIO, SENSORS_TASK_CORE, NULL},
};

void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);

    APP_LOGI(TAG, "ESP32-S3 multitasking demo, IDF %s", esp_get_idf_version());
    APP_LOGI(TAG, "cores=%d tick=%dHz heap=%" PRIu32 "B",
             chip.cores, CONFIG_FREERTOS_HZ, esp_get_free_heap_size());

    ESP_ERROR_CHECK(app_common_init());

    for (int i = 0; i < APP_TASK_COUNT; i++) {
        app_task_desc_t *task = &g_app_tasks[i];

        BaseType_t ok = xTaskCreatePinnedToCore(task->entry,
                                                task->name,
                                                task->stack_bytes,
                                                NULL,
                                                task->priority,
                                                &task->handle,
                                                task->core_id);
        if (ok != pdPASS) {
            APP_LOGE(TAG, "failed to create %s", task->name);
            esp_restart();
        }
    }

    APP_LOGI(TAG, "created %d tasks", APP_TASK_COUNT);
}
