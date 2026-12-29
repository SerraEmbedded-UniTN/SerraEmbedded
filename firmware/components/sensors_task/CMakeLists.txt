idf_component_register(
    SRCS "sensors_task.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES app_common sensors water_tank
)

# Board pin/geometry map lives next to main.c.
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../main"
)
