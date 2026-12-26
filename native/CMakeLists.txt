cmake_minimum_required(VERSION 3.18.1)
project(ugv_core C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(ugv_core SHARED
    src/android_hal.c
    src/display_config.c
    src/power_wake_manager.c
    src/butterworth_filter.c
    src/sensor_telemetry.c
    src/dual_camera_manager.c
    src/usb_ethernet_manager.c
    src/core_server.c
    src/ugv_core.c
)

target_include_directories(ugv_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(ugv_core PRIVATE
    -O2
    -Wall
    -Wextra
    -Wno-unused-parameter
    -fvisibility=default
)

# 16 KB page alignment for Android 15+ devices
if(ANDROID)
    target_link_options(ugv_core PRIVATE "-Wl,-z,max-page-size=16384")
    find_library(log-lib log)
    find_library(android-lib android)
    find_library(camera2ndk-lib camera2ndk)
    find_library(mediandk-lib mediandk)

    target_link_libraries(ugv_core
        ${log-lib}
        ${android-lib}
        ${camera2ndk-lib}
        ${mediandk-lib}
        m
    )
else()
    target_link_libraries(ugv_core pthread m)
endif()
