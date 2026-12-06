cmake_minimum_required(VERSION 3.22)
project(ScreenStretch)

set(CMAKE_CXX_STANDARD 20)

add_library(ScreenStretch SHARED
    src/main.cpp
)

# Линкуем стандартную библиотеку логов Android и dl
target_link_libraries(ScreenStretch
    log
    dl
)
