/*
 * led_task.c
 *
 * The simplest possible periodic task: toggle an LED every LED_PERIOD_MS and
 * print one short line.  It is pinned to core 1.
 *
 * With APP_LED_GPIO set to -1 the LED is simulated in the log.  Set it to a
 * real GPIO number to drive hardware.
 */

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "app_log.h"
#include "led_task.h"

#if APP_LED_GPIO >= 0
#include "driver/gpio.h"
#include "esp_err.h"
#endif

static const char *TAG = "led";

static void led_init(void)
{
#if APP_LED_GPIO >= 0
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << APP_LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    ESP_ERROR_CHECK(gpio_set_level(APP_LED_GPIO, 0));
#endif
}

static void led_write(bool on)
{
#if APP_LED_GPIO >= 0
    gpio_set_level(APP_LED_GPIO, on ? 1 : 0);
#else
    (void)on;
#endif
}

void led_task(void *pvParameters)
{
    (void)pvParameters;

    led_init();

    bool on = false;

    APP_LOGI(TAG, "started: core=%d prio=%d",
             (int)xPortGetCoreID(), (int)uxTaskPriorityGet(NULL));

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(LED_PERIOD_MS));

        on = !on;
        led_write(on);

        APP_LOGI(TAG, "LED %s", on ? "ON" : "OFF");
    }
}
