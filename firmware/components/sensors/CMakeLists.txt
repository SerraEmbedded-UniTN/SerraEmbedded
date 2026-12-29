idf_component_register(
    SRCS "sensors.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES app_common hc_sr04 freertos esp_timer
)

# Board pin map lives next to main.c.  Only the headers are needed here.
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../main"
)
