idf_component_register(
    SRCS "water_tank.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES app_common freertos esp_timer
)
