/*
 * water_tank.c
 *
 * Pure tank geometry conversion (distance -> level -> % -> volume) plus a
 * mutex-protected snapshot of the last derived state.
 */

#include "water_tank.h"

#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "esp_err.h"
#include "esp_timer.h"

#include "app_log.h"

static const char *TAG = "water_tank";

static water_tank_config_t s_cfg;
static water_tank_data_t s_data;
static SemaphoreHandle_t s_lock = NULL;

esp_err_t water_tank_init(const water_tank_config_t *config)
{
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (config->sensor_to_bottom_cm <= 0.0f ||
        config->max_level_cm <= 0.0f ||
        config->max_level_cm > config->sensor_to_bottom_cm ||
        config->full_volume_cl <= 0.0f) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_lock != NULL) {
        return ESP_ERR_INVALID_STATE; /* Already initialised. */
    }

    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
        return ESP_ERR_NO_MEM;
    }

    s_cfg = *config;
    s_data.valid = false;
    s_data.last_error = ESP_ERR_INVALID_STATE;
    s_data.updated_us = 0;

    return ESP_OK;
}

esp_err_t water_tank_update_from_distance(float distance_cm)
{
    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (distance_cm <= 0.0f) {
        return water_tank_mark_invalid(ESP_ERR_INVALID_RESPONSE);
    }

    /* Water surface height above the tank bottom.  A distance larger than
     * sensor_to_bottom_cm means the tank is empty (or the echo hit the bottom);
     * a distance smaller than sensor_to_bottom_cm - max_level_cm means the
     * water is at/above the full mark.  Both are clamped to the valid range. */
    float level_cm = s_cfg.sensor_to_bottom_cm - distance_cm;

    if (level_cm < 0.0f) {
        level_cm = 0.0f;
    } else if (level_cm > s_cfg.max_level_cm) {
        level_cm = s_cfg.max_level_cm;
    }

    water_tank_data_t next = {
        .level_cm = level_cm,
        .percent = 100.0f * level_cm / s_cfg.max_level_cm,
        .volume_cl = s_cfg.full_volume_cl * level_cm / s_cfg.max_level_cm,
        .valid = true,
        .last_error = ESP_OK,
        .updated_us = esp_timer_get_time(),
    };

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_data = next;
    xSemaphoreGive(s_lock);

    /* Temporary debug print until a web server/telemetry consumer reads the
     * snapshot; safe to remove once that exists. */
    APP_LOGI(TAG, "distance=%.1f cm level=%.1f cm (%.0f%%, %.0f cL)",
             distance_cm, next.level_cm, next.percent, next.volume_cl);

    return ESP_OK;
}

esp_err_t water_tank_mark_invalid(esp_err_t reason)
{
    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    water_tank_data_t next = {
        .level_cm = 0.0f,
        .percent = 0.0f,
        .volume_cl = 0.0f,
        .valid = false,
        .last_error = reason,
        .updated_us = esp_timer_get_time(),
    };

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_data = next;
    xSemaphoreGive(s_lock);

    return ESP_OK;
}

esp_err_t water_tank_get_snapshot(water_tank_data_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(s_lock, portMAX_DELAY);
    *out = s_data;
    xSemaphoreGive(s_lock);

    return ESP_OK;
}
