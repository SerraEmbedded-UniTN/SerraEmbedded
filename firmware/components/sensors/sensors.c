/*
 * sensors.c
 *
 * Wires the board pin map to the individual sensor drivers.
 */

#include "sensors.h"

#include <stddef.h>

#include "esp_err.h"

#include "hc_sr04.h"
#include "pins.h"

#include "app_log.h"

static const char *TAG = "sensors";

/* Initialise all sensors owned by this component and wire them to the board
 * pins from pins.h.  Currently this only sets up the HC-SR04. */
esp_err_t sensors_init(void)
{
    const hc_sr04_config_t ultrasonic = {
        .trig_pin = (gpio_num_t)PIN_HCSR04_TRIG,
        .echo_pin = (gpio_num_t)PIN_HCSR04_ECHO,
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

/* Read every configured sensor once and fill the caller's snapshot.
 *
 * The snapshot is cleared first.  Each sensor is then read independently; a
 * failed sensor is marked invalid in the snapshot and its driver error is
 * returned to the caller. */
esp_err_t sensors_read(sensors_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    *data = (sensors_data_t){0};

    esp_err_t err = hc_sr04_read_distance_cm(&data->distance_cm);
    if (err != ESP_OK) {
        data->distance_valid = false;
        return err;
    }

    data->distance_valid = true;
    return ESP_OK;
}
