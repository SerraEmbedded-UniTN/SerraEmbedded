/*
 * app_log.h
 *
 * Short logging helper.  It adds the core ID to every line so task pinning is
 * visible in the serial monitor.
 */

#pragma once

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define APP_LOGE(tag, fmt, ...) \
    ESP_LOGE(tag, "[c%d] " fmt, (int)xPortGetCoreID(), ##__VA_ARGS__)

#define APP_LOGW(tag, fmt, ...) \
    ESP_LOGW(tag, "[c%d] " fmt, (int)xPortGetCoreID(), ##__VA_ARGS__)

#define APP_LOGI(tag, fmt, ...) \
    ESP_LOGI(tag, "[c%d] " fmt, (int)xPortGetCoreID(), ##__VA_ARGS__)
