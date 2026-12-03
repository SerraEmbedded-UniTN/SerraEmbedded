/*
 * hc_sr04.c
 *
 * Blocking, polling implementation of the HC-SR04 driver.  It is meant to be
 * called from a task with a period of at least ~60 ms between measurements.
 */

#include "hc_sr04.h"

#include <inttypes.h>

#include "esp_log.h"
#include "esp_timer.h"

#define HC_SR04_TRIGGER_PULSE_US  10
#define HC_SR04_SOUND_CM_PER_US   (1.0f / 58.0f)

static const char *TAG = "hc_sr04";

static struct {
    bool initialised;
    gpio_num_t trig_pin;
    gpio_num_t echo_pin;
} s_hc_sr04;

/* Busy-wait for the given number of microseconds.
 *
 * The HC-SR04 needs a very short 10 us trigger pulse, which is far below the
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
 * Returns ESP_ERR_TIMEOUT if the level does not appear within
 * HC_SR04_TIMEOUT_US.  On success, timestamp_us (when not NULL) receives the
 * time at which the level was observed; this is used to measure the echo
 * pulse width. */
static esp_err_t wait_for_level(gpio_num_t pin, int level, int64_t *timestamp_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(pin) != level) {
        if (esp_timer_get_time() - start > HC_SR04_TIMEOUT_US) {
            return ESP_ERR_TIMEOUT;
        }
    }

    if (timestamp_us != NULL) {
        *timestamp_us = esp_timer_get_time();
    }

    return ESP_OK;
}

/* Configure the trigger as an output and the echo as a pulled-down input, then
 * store the pin numbers for later measurements.  The sensor is a singleton, so
 * only one instance can be initialised at a time. */
esp_err_t hc_sr04_init(const hc_sr04_config_t *config)
{
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_hc_sr04.initialised) {
        return ESP_ERR_INVALID_STATE;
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

    s_hc_sr04.trig_pin = config->trig_pin;
    s_hc_sr04.echo_pin = config->echo_pin;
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

    gpio_reset_pin(s_hc_sr04.trig_pin);
    gpio_reset_pin(s_hc_sr04.echo_pin);

    s_hc_sr04.initialised = false;
    return ESP_OK;
}

/* Perform one complete HC-SR04 measurement:
 *   1. wait until any previous echo has ended;
 *   2. send the 10 us trigger pulse;
 *   3. time how long ECHO stays high;
 *   4. convert that time to centimetres and validate the result.
 *
 * The function blocks for up to ~30 ms while waiting for the echo, so call it
 * from a task, not from an interrupt. */
esp_err_t hc_sr04_read_distance_cm(float *distance_cm)
{
    if (distance_cm == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_hc_sr04.initialised) {
        return ESP_ERR_INVALID_STATE;
    }

    /* Make sure no previous echo is still active. */
    esp_err_t err = wait_for_level(s_hc_sr04.echo_pin, 0, NULL);
    if (err != ESP_OK) {
        return err;
    }

    /* 10 us trigger pulse. */
    gpio_set_level(s_hc_sr04.trig_pin, 1);
    delay_us(HC_SR04_TRIGGER_PULSE_US);
    gpio_set_level(s_hc_sr04.trig_pin, 0);

    int64_t rise_us;
    int64_t fall_us;

    err = wait_for_level(s_hc_sr04.echo_pin, 1, &rise_us);
    if (err != ESP_OK) {
        return err;
    }

    err = wait_for_level(s_hc_sr04.echo_pin, 0, &fall_us);
    if (err != ESP_OK) {
        return err;
    }

    int64_t pulse_us = fall_us - rise_us;
    if (pulse_us <= 0) {
        ESP_LOGW(TAG, "invalid echo width: %" PRId64 " us", pulse_us);
        return ESP_ERR_INVALID_RESPONSE;
    }

    float distance = (float)pulse_us * HC_SR04_SOUND_CM_PER_US;

    if (distance < HC_SR04_MIN_DISTANCE_CM || distance > HC_SR04_MAX_DISTANCE_CM) {
        ESP_LOGW(TAG, "echo %" PRId64 " us => %.1f cm outside %.0f..%.0f cm",
                 pulse_us, distance,
                 HC_SR04_MIN_DISTANCE_CM, HC_SR04_MAX_DISTANCE_CM);
        return ESP_ERR_INVALID_RESPONSE;
    }

    ESP_LOGD(TAG, "echo %" PRId64 " us => %.1f cm", pulse_us, distance);

    *distance_cm = distance;
    return ESP_OK;
}
