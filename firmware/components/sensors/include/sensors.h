/*
 * sensors.h
 *
 * High-level sensor component.  It owns the board's sensors and exposes one
 * read function that returns a snapshot of all of them.
 *
 * Currently only the HC-SR04 ultrasonic distance sensor is present.
 */

#pragma once

#include <stdbool.h>

#include "esp_err.h"

/* Snapshot of all sensor values produced by one call to sensors_read(). */
typedef struct {
    float distance_cm;      /* Last measured distance in centimetres. */
    bool distance_valid;    /* True only when distance_cm was read successfully. */
} sensors_data_t;

/* Initialise every on-board sensor. */
esp_err_t sensors_init(void);

/* Read every sensor once.  On error the snapshot is still filled in, with the
 * failing sensor(s) marked invalid, and the driver error is returned. */
esp_err_t sensors_read(sensors_data_t *data);
