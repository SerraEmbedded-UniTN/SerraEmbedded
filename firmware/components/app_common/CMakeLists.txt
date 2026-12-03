idf_component_register(
    SRCS "app_common.c"
    INCLUDE_DIRS "include"
    REQUIRES freertos
    PRIV_REQUIRES esp_common log
)
