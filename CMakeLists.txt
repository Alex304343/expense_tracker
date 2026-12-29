cmake_minimum_required(VERSION 3.25)
project(Expense_tracker VERSION 1.0 LANGUAGES CXX)

# Общая INTERFACE-цель для настроек компиляции всех наших модулей
add_library(warnings INTERFACE)
add_library(Project::warnings ALIAS warnings)

# 1. Флаги компиляции (только в Debug)
target_compile_options(warnings INTERFACE
    "$<$<CONFIG:Debug>:-Wall;-Wextra;-Wpedantic;-fsanitize=address,leak,undefined;-fno-omit-frame-pointer>"
)

# 2. Флаги линковки (только в Debug)
target_link_options(warnings INTERFACE
    "$<$<CONFIG:Debug>:-fsanitize=address,leak,undefined>"
)

target_compile_features(warnings INTERFACE cxx_std_23)

add_subdirectory(src)

option(BUILD_TESTS "Build unit tests" OFF)
