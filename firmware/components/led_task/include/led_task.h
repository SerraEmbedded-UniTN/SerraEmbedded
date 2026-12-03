#pragma once

#define LED_TASK_NAME  "led"
#define LED_TASK_PRIO  2
#define LED_TASK_CORE  1
#define LED_TASK_STACK 2048
#define LED_PERIOD_MS  3000

/* Set to a GPIO number to drive a real LED, or -1 to only log the state. */
#define APP_LED_GPIO   (-1)

void led_task(void *pvParameters);
