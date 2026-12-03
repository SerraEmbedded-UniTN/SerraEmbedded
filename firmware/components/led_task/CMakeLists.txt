idf_component_register(
    SRCS "led_task.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES app_common esp_driver_gpio
)
