idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES app_common worker_task led_task monitor_task sensors_task
)
