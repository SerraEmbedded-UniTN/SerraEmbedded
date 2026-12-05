/*
 * hc_sr04.c
 *
 * Blocking, polling implementation of the HC-SR04 driver.  It is meant to be
 * called from a task with a period of at least ~60 ms between measurements.
 *
 * The configuration is copied into a singleton at init time, so every
 * measurement uses the same calibrated range, offset and filter settings.
 */

#include "hc_sr04.h"

#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_timer.h"

#define HC_SR04_SOUND_CM_PER_US   (1.0f / 58.0f)

static const char *TAG = "hc_sr04";

static struct {
    bool initialised;
    hc_sr04_config_t cfg;
} s_hc_sr04;

/* Busy-wait for the given number of microseconds.
 *
 * The HC-SR04 needs a very short trigger pulse, which is far below the
 * scheduler tick (10 ms at 100 Hz), so vTaskDelay() cannot be used here. */
static void delay_us(uint32_t us)
{
    int64_t start = esp_timer_get_time();

    while (esp_timer_get_time() - start < (int64_t)us) {
        /* busy wait: the trigger pulse is too short for vTaskDelay */
    }
}

/* Poll a GPIO until it reaches the requested level.
 *
 * Returns ESP_ERR_TIMEOUT if the level does not appear within timeout_us.
 * On success, timestamp_us (when not NULL) receives the time at which the
 * level was observed; this is used to measure the echo pulse width. */
static esp_err_t wait_for_level(gpio_num_t pin, int level, uint32_t timeout_us,
                                int64_t *timestamp_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(pin) != level) {
        if (esp_timer_get_time() - start > (int64_t)timeout_us) {
            return ESP_ERR_TIMEOUT;
        }
    }

    if (timestamp_us != NULL) {
        *timestamp_us = esp_timer_get_time();
    }

    return ESP_OK;
}

/* Sort a small array in place and return its median.
 *
 * The median rejects a single unusually short or long echo much better than an
 * average, which is why it is used for the optional sample filter. */
static float median(float *values, uint8_t count)
{
    for (uint8_t i = 1; i < count; i++) {
        float value = values[i];
        int j = (int)i - 1;

        while (j >= 0 && values[j] > value) {
            values[j + 1] = values[j];
            j--;
        }

        values[j + 1] = value;
    }

    if ((count % 2U) != 0U) {
        return values[count / 2U];
    }

    return (values[count / 2U - 1U] + values[count / 2U]) / 2.0f;
}

/* Take one raw measurement: wait for an idle echo line, send the trigger
 * pulse, time the echo, convert it to centimetres and apply the range check.
 * The calibration offset is applied later, after any median filtering. */
static esp_err_t read_raw_distance_cm(float *distance_cm)
{
    const hc_sr04_config_t *cfg = &s_hc_sr04.cfg;

    /* Make sure no previous echo is still active. */
    esp_err_t err = wait_for_level(cfg->echo_pin, 0, cfg->timeout_us, NULL);
    if (err != ESP_OK) {
        return err;
    }

    /* Trigger pulse (datasheet: at least 10 us high). */
    gpio_set_level(cfg->trig_pin, 1);
    delay_us(cfg->trigger_pulse_us);
    gpio_set_level(cfg->trig_pin, 0);

    int64_t rise_us;
    int64_t fall_us;

    err = wait_for_level(cfg->echo_pin, 1, cfg->timeout_us, &rise_us);
    if (err != ESP_OK) {
        return err;
    }

    err = wait_for_level(cfg->echo_pin, 0, cfg->timeout_us, &fall_us);
    if (err != ESP_OK) {
        return err;
    }

    int64_t pulse_us = fall_us - rise_us;
    if (pulse_us <= 0) {
        ESP_LOGW(TAG, "invalid echo width: %" PRId64 " us", pulse_us);
        return ESP_ERR_INVALID_RESPONSE;
    }

    float distance = (float)pulse_us * HC_SR04_SOUND_CM_PER_US;

    if (distance < cfg->min_distance_cm || distance > cfg->max_distance_cm) {
        ESP_LOGW(TAG, "echo %" PRId64 " us => %.1f cm outside %.0f..%.0f cm",
                 pulse_us, distance,
                 cfg->min_distance_cm, cfg->max_distance_cm);
        return ESP_ERR_INVALID_RESPONSE;
    }

    ESP_LOGD(TAG, "echo %" PRId64 " us => %.1f cm", pulse_us, distance);

    *distance_cm = distance;
    return ESP_OK;
}

/* Configure the trigger as an output and the echo as a pulled-down input, then
 * store the pin numbers and calibration values for later measurements.  The
 * sensor is a singleton, so only one instance can be initialised at a time. */
esp_err_t hc_sr04_init(const hc_sr04_config_t *config)
{
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_hc_sr04.initialised) {
        return ESP_ERR_INVALID_STATE;
    }

    if (config->trig_pin == config->echo_pin ||
        config->timeout_us == 0 ||
        config->trigger_pulse_us < HC_SR04_MIN_TRIGGER_PULSE_US ||
        config->min_distance_cm < 0.0f ||
        config->max_distance_cm <= config->min_distance_cm ||
        config->samples == 0 ||
        config->samples > HC_SR04_MAX_SAMPLES) {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t trig = {
        .pin_bit_mask = 1ULL << config->trig_pin,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    gpio_config_t echo = {
        .pin_bit_mask = 1ULL << config->echo_pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&trig);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_config(&echo);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_set_level(config->trig_pin, 0);
    if (err != ESP_OK) {
        return err;
    }

    s_hc_sr04.cfg = *config;
    s_hc_sr04.initialised = true;

    return ESP_OK;
}

/* Return both pins to their reset state and mark the driver uninitialised, so
 * hc_sr04_init() can be called again. */
esp_err_t hc_sr04_deinit(void)
{
    if (!s_hc_sr04.initialised) {
        return ESP_ERR_INVALID_STATE;
    }

    gpio_reset_pin(s_hc_sr04.cfg.trig_pin);
    gpio_reset_pin(s_hc_sr04.cfg.echo_pin);

    s_hc_sr04.initialised = false;
    return ESP_OK;
}

/* Perform one complete measurement:
 *   1. take cfg.samples raw readings (with the required delay between them);
 *   2. combine them with the median filter;
 *   3. apply the calibration offset.
 *
 * The function blocks while waiting for echoes, so call it from a task, not
 * from an interrupt.  With samples > 1 it also delays between readings. */
esp_err_t hc_sr04_read_distance_cm(float *distance_cm)
{
    if (distance_cm == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_hc_sr04.initialised) {
        return ESP_ERR_INVALID_STATE;
    }

    float samples[HC_SR04_MAX_SAMPLES];
    uint8_t count = s_hc_sr04.cfg.samples;

    for (uint8_t i = 0; i < count; i++) {
        /* The sensor needs time to settle between trigger pulses. */
        if (i > 0) {
            vTaskDelay(pdMS_TO_TICKS(HC_SR04_MIN_INTERVAL_MS));
        }

        esp_err_t err = read_raw_distance_cm(&samples[i]);
        if (err != ESP_OK) {
            return err;
        }
    }

    float measured = (count == 1U) ? samples[0] : median(samples, count);
    float calibrated = measured + s_hc_sr04.cfg.offset_cm;

    if (calibrated < 0.0f) {
        ESP_LOGW(TAG, "calibrated distance %.1f cm is negative", calibrated);
        return ESP_ERR_INVALID_RESPONSE;
    }

    ESP_LOGD(TAG, "raw=%.1f offset=%.1f calibrated=%.1f cm",
             measured, s_hc_sr04.cfg.offset_cm, calibrated);

    *distance_cm = calibrated;
    return ESP_OK;
}
