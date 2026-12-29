/*
 * sensors.h
 *
 * High-level sensor component.  It owns the board's sensors, polls them
 * periodically from sensors_task and stores the latest reading of every sensor
 * in a shared snapshot protected by a mutex.
 *
 * Consumers (web server, telemetry, display, ...) must never call sensor
 * drivers directly.  They read the last stored values with
 * sensors_get_snapshot() or sensors_get_reading().
 *
 * ---------------------------------------------------------------------------
 * How to add a future sensor driver
 * ---------------------------------------------------------------------------
 * Each physical sensor (temperature, soil moisture, ...) gets its own driver
 * component (like components/hc_sr04) with its own config struct and API.  The
 * driver contract is:
 *
 *   esp_err_t <driver>_init(const <driver>_config_t *config);
 *       Configure the hardware once.  The config (pins, calibration, range,
 *       filtering, ...) is passed in by sensors.c from pins.h / board values.
 *       Return ESP_ERR_INVALID_ARG for bad config and the esp_err_t of the
 *       failing peripheral call otherwise.
 *
 *   esp_err_t <driver>_read_<unit>(float *value);
 *       Perform ONE blocking measurement and write it to *value in a single,
 *       documented unit (e.g. cm, degC, %).  Return ESP_OK on success, or an
 *       esp_err_t (ESP_ERR_TIMEOUT, ESP_ERR_INVALID_RESPONSE, ...) on failure.
 *       Must not write *value on failure.
 *       Call from a task context only, never from an ISR, and never take the
 *       sensors component mutex: sensors.c owns the shared state and locking.
 *       The driver is stateless with respect to shared data; it only keeps
 *       its own hardware configuration.
 *
 * sensors.c then:
 *   1. calls <driver>_init() in sensors_init();
 *   2. calls <driver>_read_<unit>() once per sensors_update(), inside the
 *      non-locking part, and stores the result in reading[SENSOR_ID_...];
 *   3. publishes the whole snapshot under the mutex.
 *
 * Adding a sensor therefore means: add a SENSOR_ID_* enum value here, init the
 * driver in sensors_init(), and add one read block in sensors_update().  The
 * snapshot struct and the getters stay unchanged.
 * ---------------------------------------------------------------------------
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Every sensor in the project gets one ID here.  The unit is part of the name. */
typedef enum {
    SENSOR_ID_DISTANCE_CM = 0,   /* HC-SR04 ultrasonic distance in centimetres. */
    /* SENSOR_ID_TEMPERATURE_C, */
    /* SENSOR_ID_SOIL_MOISTURE_PCT, */
    SENSOR_ID_COUNT              /* Sentinel: number of sensors. */
} sensor_id_t;

/* One standardized reading for any sensor. */
typedef struct {
    float value;          /* Meaning depends on sensor_id_t (cm, degC, %, ...). */
    bool valid;           /* true only if the last read succeeded. */
    esp_err_t last_error; /* ESP_OK when valid, driver error otherwise. */
    int64_t updated_us;   /* esp_timer_get_time() of the last read attempt. */
} sensor_reading_t;

/* Complete snapshot of all sensors.  Safe to copy and pass around by value. */
typedef struct {
    sensor_reading_t reading[SENSOR_ID_COUNT];
    int64_t scan_us;      /* Timestamp of the last sensors_update() call. */
} sensors_snapshot_t;

/* Create the mutex and initialise every on-board sensor driver. */
esp_err_t sensors_init(void);

/* Read every sensor once and publish the result to the shared snapshot.
 * Intended to be called only from sensors_task (one writer). */
esp_err_t sensors_update(void);

/* Copy the latest snapshot into *out.  Safe to call from any task/context.
 * Returns ESP_ERR_INVALID_STATE if sensors_init() has not run (or its mutex
 * could not be created). */
esp_err_t sensors_get_snapshot(sensors_snapshot_t *out);

/* Convenience getter for a single sensor reading. */
esp_err_t sensors_get_reading(sensor_id_t id, sensor_reading_t *out);
