/*
 * sensors_task.c
 *
 * Runs the sensors component once per SENSORS_PERIOD_MS, publishes the raw
 * readings to the shared snapshot, feeds the ultrasonic distance to the
 * water_tank component and logs the derived tank state.  Pinned to core 0.
 */

#include "sensors_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"

#include "app_log.h"
#include "pins.h"
#include "sensors.h"
#include "water_tank.h"

static const char *TAG = "sensors";

/* Entry point for the FreeRTOS task.
 *
 * Initialises the sensors and water_tank components once, then loops forever:
 * read all sensors (which publishes the shared snapshot), update the tank
 * state, log the result, and wait for the next period.  If initialisation
 * fails there is no point in continuing, so the task deletes itself. */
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

    const water_tank_config_t tank_cfg = {
        .sensor_to_bottom_cm = WATER_TANK_SENSOR_TO_BOTTOM_CM,
        .max_level_cm = WATER_TANK_MAX_LEVEL_CM,
        .full_volume_cl = WATER_TANK_FULL_VOLUME_CL,
    };

    err = water_tank_init(&tank_cfg);
    if (err != ESP_OK) {
        APP_LOGE(TAG, "water_tank init failed: %s", esp_err_to_name(err));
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

        sensor_reading_t distance = {0};
        if (sensors_get_reading(SENSOR_ID_DISTANCE_CM, &distance) == ESP_OK) {
            if (distance.valid) {
                water_tank_update_from_distance(distance.value);
            } else {
                water_tank_mark_invalid(distance.last_error);
            }
        }

        water_tank_data_t tank;
        if (water_tank_get_snapshot(&tank) == ESP_OK && !tank.valid) {
            APP_LOGW(TAG, "tank level invalid: %s",
                     esp_err_to_name(tank.last_error));
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSORS_PERIOD_MS));
    }
}
