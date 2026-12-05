/*
 * hc_sr04.h
 *
 * Minimal HC-SR04 ultrasonic distance sensor driver.
 *
 * A measurement sends a 10 us pulse on TRIG and measures how long ECHO stays
 * high.  Distance in centimetres is calculated with the standard
 * distance = pulse_us / 58 formula (speed of sound, round trip).
 *
 * ---------------------------------------------------------------------------
 * What can be tuned in software
 * ---------------------------------------------------------------------------
 *   Range        : HC_SR04_DEFAULT_MIN_DISTANCE_CM / MAX_DISTANCE_CM and the
 *                  echo timeout.  Readings outside the window are rejected.
 *   Calibration  : HC_SR04_DEFAULT_OFFSET_CM is added to every measurement to
 *                  compensate for a constant mounting/electronics error.
 *   Filtering    : HC_SR04_DEFAULT_SAMPLES > 1 takes several readings and
 *                  returns the median.  This makes the output more stable and
 *                  rejects single noisy echoes, at the cost of extra time.
 *   Timing       : trigger pulse width, echo timeout and the delay between
 *                  filtered samples.
 *
 * What cannot be tuned in software:
 *   Angle / field of view (~15 degrees) and acoustic sensitivity are fixed by
 *   the transducer hardware.  Aim the sensor mechanically and keep the target
 *   inside its range; there is no gain or beam-width register to configure.
 * ---------------------------------------------------------------------------
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

/* ----------------------------- Calibration ------------------------------ */

/* Maximum time to wait for an echo edge.  30 ms covers roughly 5 m, which is
 * beyond the reliable range of the sensor. */
#define HC_SR04_DEFAULT_TIMEOUT_US          30000

/* TRIG high time.  The datasheet requires at least 10 us. */
#define HC_SR04_DEFAULT_TRIGGER_PULSE_US    10

/* Accepted raw distance window.  The datasheet says 2-400 cm, but the sensor
 * commonly returns usable echoes a little beyond that, so allow some margin. */
#define HC_SR04_DEFAULT_MIN_DISTANCE_CM     2.0f
#define HC_SR04_DEFAULT_MAX_DISTANCE_CM     30.0f

/* Constant correction added to the measured distance.  Positive values make
 * the reported distance larger; negative values make it smaller. */
#define HC_SR04_DEFAULT_OFFSET_CM           -0.3f

/* Readings per call.  1 = no filtering.  Values up to HC_SR04_MAX_SAMPLES are
 * allowed; odd values work best with the median filter. */
#define HC_SR04_DEFAULT_SAMPLES             3

/* --------------------------- Fixed limits -------------------------------- */

#define HC_SR04_MAX_SAMPLES                 9
#define HC_SR04_MIN_TRIGGER_PULSE_US        10
#define HC_SR04_MIN_INTERVAL_MS             60  /* Between filtered samples. */

/* Hardware configuration and calibration passed to hc_sr04_init(). */
typedef struct {
    gpio_num_t trig_pin;          /* GPIO connected to the sensor's TRIG input. */
    gpio_num_t echo_pin;          /* GPIO connected to ECHO (through a divider on 5 V sensors). */

    uint32_t timeout_us;          /* Maximum accepted echo width / wait time. */
    uint32_t trigger_pulse_us;    /* TRIG high time, minimum 10 us. */

    float min_distance_cm;        /* Smallest accepted raw distance. */
    float max_distance_cm;        /* Largest accepted raw distance. */
    float offset_cm;              /* Calibration offset added to the result. */

    uint8_t samples;              /* Readings per call, combined by median. */
} hc_sr04_config_t;

/* Configure the TRIG output and the ECHO input, and store the calibration
 * values for later measurements.  Only one sensor is supported at a time; call
 * hc_sr04_deinit() before initialising another one.
 *
 * Returns ESP_ERR_INVALID_ARG if a configuration value is outside its allowed
 * range (for example samples > HC_SR04_MAX_SAMPLES or max <= min). */
esp_err_t hc_sr04_init(const hc_sr04_config_t *config);

/* Perform one measurement.  When samples > 1 this takes several readings and
 * returns their median, applying the calibration offset afterwards.
 *
 * Returns ESP_OK and writes the distance in cm on success,
 * ESP_ERR_INVALID_STATE if not initialised,
 * ESP_ERR_TIMEOUT if no echo arrived,
 * or ESP_ERR_INVALID_RESPONSE if an echo width is out of range. */
esp_err_t hc_sr04_read_distance_cm(float *distance_cm);

/* Release the pins and forget the current configuration. */
esp_err_t hc_sr04_deinit(void);
