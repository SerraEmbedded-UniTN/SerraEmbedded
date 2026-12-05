/*
 * app_common.c
 *
 * Creates the queue/mutex and implements the small mutex-protected API used by
 * the worker and monitor tasks.
 */

#include "app_common.h"

#include "esp_log.h"

static const char *TAG = "common";

QueueHandle_t g_sample_queue;
SemaphoreHandle_t g_state_mutex;

static int s_processed;
static int s_last_value;

esp_err_t app_common_init(void)
{
    g_sample_queue = xQueueCreate(APP_QUEUE_LENGTH, sizeof(sensor_sample_t));
    g_state_mutex = xSemaphoreCreateMutex();

    if (g_sample_queue == NULL || g_state_mutex == NULL) {
        ESP_LOGE(TAG, "out of heap");
        return ESP_ERR_NO_MEM;
    }

    s_processed = 0;
    s_last_value = 0;

    ESP_LOGI(TAG, "queue and mutex ready");
    return ESP_OK;
}

void app_common_add_processed(int value)
{
    if (xSemaphoreTake(g_state_mutex, portMAX_DELAY) == pdTRUE) {
        s_processed++;
        s_last_value = value;
        xSemaphoreGive(g_state_mutex);
    }
}

int app_common_get_processed(void)
{
    int value = 0;

    if (xSemaphoreTake(g_state_mutex, portMAX_DELAY) == pdTRUE) {
        value = s_processed;
        xSemaphoreGive(g_state_mutex);
    }

    return value;
}

int app_common_get_last_value(void)
{
    int value = 0;

    if (xSemaphoreTake(g_state_mutex, portMAX_DELAY) == pdTRUE) {
        value = s_last_value;
        xSemaphoreGive(g_state_mutex);
    }

    return value;
}
