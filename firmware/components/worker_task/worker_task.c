/*
 * worker_task.c
 *
 * The consumer.  It blocks on the queue, doubles the received value, updates
 * the shared counter, and prints one short line per sample.  It is pinned to
 * core 1.
 */

#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "app_common.h"
#include "app_log.h"
#include "worker_task.h"

static const char *TAG = "worker";

void worker_task(void *pvParameters)
{
    (void)pvParameters;

    APP_LOGI(TAG, "started: core=%d prio=%d",
             (int)xPortGetCoreID(), (int)uxTaskPriorityGet(NULL));

    while (true) {
        sensor_sample_t sample;

        if (xQueueReceive(g_sample_queue, &sample, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        int result = sample.value * 2;
        app_common_add_processed(result);

        APP_LOGI(TAG, "got #%" PRIu32 " val=%d -> %d",
                 sample.id, sample.value, result);
    }
}
