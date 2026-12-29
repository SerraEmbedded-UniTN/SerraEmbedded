/*
 * sensors_task.c
 *
 * Runs the sensors component once per SENSORS_PERIOD_MS, publishing the
 * readings to the shared snapshot and logging them.  Pinned to core 0.
 */

#include "sensors_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"

#include "app_log.h"
#include "sensors.h"

static const char *TAG = "sensors";

/* Entry point for the FreeRTOS task.
 *
 * Initialises the sensors component once, then loops forever: read all
 * sensors (which publishes the shared snapshot), log the result, and wait for
 * the next period.  If initialisation fails there is no point in continuing,
 * so the task deletes itself. */
void sensors_task(void *pvParameters)
{
    (void)pvParameters;

    APP_LOGI(TAG, "started: core=%d prio=%d",
             (int)xPortGetCoreID(), (int)uxTaskPriorityGet(NULL));

    esp_err_t err = sensors_init();
    if (err != ESP_OK) {
        APP_LOGE(TAG, "init failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }

    /* Absolute wake time: keeps the sampling period stable even if a read or
     * the logging takes slightly longer than usual. */
    TickType_t last_wake = xTaskGetTickCount();

    while (true) {
        err = sensors_update();
        if (err != ESP_OK) {
            APP_LOGW(TAG, "sensor update failed: %s", esp_err_to_name(err));
        }

        sensor_reading_t distance;
        if (sensors_get_reading(SENSOR_ID_DISTANCE_CM, &distance) == ESP_OK) {
            if (distance.valid) {
                APP_LOGI(TAG, "distance=%.1f cm", distance.value);
            } else {
                APP_LOGW(TAG, "distance invalid: %s",
                         esp_err_to_name(distance.last_error));
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSORS_PERIOD_MS));
    }
}
