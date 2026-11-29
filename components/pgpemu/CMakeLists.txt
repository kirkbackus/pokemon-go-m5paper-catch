file(GLOB sources src/*.c)
list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/src/battery.c")
idf_component_register(SRCS ${sources} INCLUDE_DIRS src
    REQUIRES bt nvs_flash esp_timer esp_system esp_app_format app_update
             esp_partition espcoredump mbedtls driver)
