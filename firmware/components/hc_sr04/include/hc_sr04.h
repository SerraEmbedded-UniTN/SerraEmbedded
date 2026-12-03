/*
 * hc_sr04.h
 *
 * Minimal HC-SR04 ultrasonic distance sensor driver.
 *
 * A measurement sends a 10 us pulse on TRIG and measures how long ECHO stays
 * high.  Distance in centimetres is calculated with the standard
 * distance = pulse_us / 58 formula (speed of sound, round trip).
 */

#pragma once

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"

/* Maximum time to wait for an echo edge.  30 ms covers the sensor's ~4 m
 * range plus some margin. */
#define HC_SR04_TIMEOUT_US          30000

/* Valid measurement window of the HC-SR04.  The datasheet says 2-400 cm, but
 * the sensor commonly returns usable echoes a little beyond that, so allow
 * some margin before rejecting a measurement. */
#define HC_SR04_MIN_DISTANCE_CM     2.0f
#define HC_SR04_MAX_DISTANCE_CM     450.0f

/* Hardware configuration passed to hc_sr04_init(). */
typedef struct {
    gpio_num_t trig_pin;  /* GPIO connected to the sensor's TRIG input. */
    gpio_num_t echo_pin;  /* GPIO connected to ECHO (through a divider on 5 V sensors). */
} hc_sr04_config_t;

/* Configure the TRIG output and ECHO input.  Only one sensor is supported at a
 * time; call hc_sr04_deinit() before initialising another one. */
esp_err_t hc_sr04_init(const hc_sr04_config_t *config);

/* Perform one measurement.  Returns ESP_OK and writes the distance in cm on
 * success, ESP_ERR_INVALID_STATE if not initialised, ESP_ERR_TIMEOUT if no echo
 * arrived, or ESP_ERR_INVALID_RESPONSE if the echo width is out of range. */
esp_err_t hc_sr04_read_distance_cm(float *distance_cm);

/* Release the pins and forget the current configuration. */
esp_err_t hc_sr04_deinit(void);
