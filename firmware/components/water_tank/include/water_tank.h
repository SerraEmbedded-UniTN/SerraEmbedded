/*
 * water_tank.h
 *
 * Tank geometry / domain logic.  Converts the raw distance measured by the
 * ultrasonic sensor (sensor face -> water surface, in cm) into water level,
 * fill percentage and volume in centilitres.
 *
 * This component is pure logic + shared state: it does not touch GPIO, drivers
 * or the sensors component.  sensors_task feeds it the distance from
 * sensors_get_reading(); consumers (web server, telemetry, display, ...) read
 * the derived values with water_tank_get_snapshot().
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Board-specific tank geometry, passed in by the wiring code. */
typedef struct {
    float sensor_to_bottom_cm;  /* Sensor face -> inside bottom of the tank. */
    float max_level_cm;         /* Water height when full (<= sensor_to_bottom_cm). */
    float full_volume_cl;       /* Volume in centilitres when level == max_level_cm. */
} water_tank_config_t;

/* Derived tank state.  Linear tank assumption: volume scales with level. */
typedef struct {
    float level_cm;       /* Water height above tank bottom (0..max_level_cm). */
    float percent;        /* Fill percentage (0..100). */
    float volume_cl;      /* Water volume in centilitres (0..full_volume_cl). */
    bool valid;           /* false if the last distance reading was unusable. */
    esp_err_t last_error; /* ESP_OK when valid, source error otherwise. */
    int64_t updated_us;   /* esp_timer_get_time() of the last update. */
} water_tank_data_t;

/* Create the mutex and validate/store the tank geometry. */
esp_err_t water_tank_init(const water_tank_config_t *config);

/* Convert a valid distance_cm (sensor face -> water surface) into level,
 * percentage and volume, and publish the result.  Called by sensors_task. */
esp_err_t water_tank_update_from_distance(float distance_cm);

/* Mark the tank data invalid (no usable distance measurement this cycle). */
esp_err_t water_tank_mark_invalid(esp_err_t reason);

/* Copy the latest tank state into *out.  Safe to call from any task. */
esp_err_t water_tank_get_snapshot(water_tank_data_t *out);
