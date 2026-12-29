/*
 * sensors.c
 *
 * Wires the board pin map to the individual sensor drivers, polls them and
 * keeps the latest readings in a mutex-protected snapshot.
 */

#include "sensors.h"

#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "esp_err.h"
#include "esp_timer.h"

#include "hc_sr04.h"
#include "pins.h"

#include "app_log.h"

static const char *TAG = "sensors";

/* Shared state: written only by sensors_update(), read by any consumer.
 * The mutex is created in sensors_init(); a NULL mutex means "not ready". */
static sensors_snapshot_t s_snapshot;
static SemaphoreHandle_t s_lock = NULL;

/* Initialise all sensors owned by this component and wire them to the board
 * pins from pins.h.  Currently this only sets up the HC-SR04. */
esp_err_t sensors_init(void)
{
    if (s_lock != NULL) {
        return ESP_ERR_INVALID_STATE; /* Already initialised. */
    }

    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
        return ESP_ERR_NO_MEM;
    }

    /* Start with every reading invalid until the first sensors_update(). */
    for (int i = 0; i < SENSOR_ID_COUNT; i++) {
        s_snapshot.reading[i].valid = false;
        s_snapshot.reading[i].last_error = ESP_ERR_INVALID_STATE;
    }

    const hc_sr04_config_t ultrasonic = {
        .trig_pin = (gpio_num_t)PIN_HCSR04_TRIG,
        .echo_pin = (gpio_num_t)PIN_HCSR04_ECHO,

        /* Calibration values.  Change these (or the HC_SR04_DEFAULT_*
         * macros in hc_sr04.h) to tune the deployed sensor. */
        .timeout_us = HC_SR04_DEFAULT_TIMEOUT_US,
        .trigger_pulse_us = HC_SR04_DEFAULT_TRIGGER_PULSE_US,
        .min_distance_cm = HC_SR04_DEFAULT_MIN_DISTANCE_CM,
        .max_distance_cm = HC_SR04_DEFAULT_MAX_DISTANCE_CM,
        .offset_cm = HC_SR04_DEFAULT_OFFSET_CM,
        .samples = HC_SR04_DEFAULT_SAMPLES,
    };

    esp_err_t err = hc_sr04_init(&ultrasonic);
    if (err != ESP_OK) {
        APP_LOGE(TAG, "HC-SR04 init failed: %s", esp_err_to_name(err));
        return err;
    }

    APP_LOGI(TAG, "HC-SR04 ready (trig=%d echo=%d)",
             PIN_HCSR04_TRIG, PIN_HCSR04_ECHO);

    return ESP_OK;
}

/* Read every configured sensor once and publish the result to the shared
 * snapshot.  A failed sensor is marked invalid and does not prevent the other
 * sensors from being read.
 *
 * The drivers are called WITHOUT holding the mutex, because a measurement can
 * block for a long time (the HC-SR04 takes ~120 ms with 3 samples).  The mutex
 * is held only for the struct copy that publishes the snapshot.
 *
 * To add a future sensor: add its SENSOR_ID_* enum value in sensors.h, init
 * its driver in sensors_init(), and add one read block below. */
esp_err_t sensors_update(void)
{
    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    sensors_snapshot_t local = {0};
    esp_err_t first_error = ESP_OK;

    /* --- HC-SR04 ultrasonic distance --- */
    float distance_cm = 0.0f;
    esp_err_t err = hc_sr04_read_distance_cm(&distance_cm);

    sensor_reading_t *distance = &local.reading[SENSOR_ID_DISTANCE_CM];
    distance->updated_us = esp_timer_get_time();
    if (err == ESP_OK) {
        distance->value = distance_cm;
        distance->valid = true;
        distance->last_error = ESP_OK;
    } else {
        distance->valid = false;
        distance->last_error = err;
        if (first_error == ESP_OK) {
            first_error = err;
        }
    }

    local.scan_us = esp_timer_get_time();

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_snapshot = local;
    xSemaphoreGive(s_lock);

    return first_error;
}

/* Copy the latest snapshot out so the caller can inspect/format it without
 * holding the lock.  Safe to call from any task. */
esp_err_t sensors_get_snapshot(sensors_snapshot_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(s_lock, portMAX_DELAY);
    *out = s_snapshot;
    xSemaphoreGive(s_lock);

    return ESP_OK;
}

/* Convenience getter for a single sensor. */
esp_err_t sensors_get_reading(sensor_id_t id, sensor_reading_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (id < 0 || id >= SENSOR_ID_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    sensors_snapshot_t snapshot;
    esp_err_t err = sensors_get_snapshot(&snapshot);
    if (err != ESP_OK) {
        return err;
    }

    *out = snapshot.reading[id];
    return ESP_OK;
}
