idf_component_register(
    SRCS "hc_sr04.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_gpio
    PRIV_REQUIRES esp_timer log freertos
)
