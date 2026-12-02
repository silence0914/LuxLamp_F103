
set(APP_SOURCES
        Src/single_instance.c
        Src/app_dimmer.c
        Src/app_potentiometer.c
        Src/app_sensor_manager.c
        Src/app_ldr.c
        Inc/app_ldr.h
        Src/app_hal_callback.c
        Src/log.c
)

set(APP_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

add_library(app OBJECT ${APP_SOURCES})

target_include_directories(app PUBLIC ${APP_INCLUDES})

target_link_libraries(app PUBLIC stm32cubemx drv tool)
