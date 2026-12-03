/*
 * sensor_task.c
 *
 * The producer.  Every SENSOR_PERIOD_MS it creates one dummy sample and sends
 * it to the queue.  It is pinned to core 0.
 */

#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "app_common.h"
#include "app_log.h"
#include "sensor_task.h"

static const char *TAG = "sensor";

void sensor_task(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_wake = xTaskGetTickCount();
    uint32_t id = 0;

    APP_LOGI(TAG, "started: core=%d prio=%d",
             (int)xPortGetCoreID(), (int)uxTaskPriorityGet(NULL));

    while (true) {
        /* Wait one period before the first sample so boot output stays short. */
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));

        sensor_sample_t sample = {
            .id = ++id,
            .value = (int)(id * 10U),
        };

        if (xQueueSend(g_sample_queue, &sample, 0) == pdPASS) {
            APP_LOGI(TAG, "sent #%" PRIu32 " val=%d", sample.id, sample.value);
        } else {
            APP_LOGW(TAG, "queue full, dropped #%" PRIu32, sample.id);
        }
    }
}
