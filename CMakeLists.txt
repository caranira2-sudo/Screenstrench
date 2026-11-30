
cmake_minimum_required(VERSION 3.22)

project(ScreenStrench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(MOD_ID "screenstrench" CACHE STRING "Mod ID")
set(MOD_NAME "ScreenStrench 2.0" CACHE STRING "Mod name")
set(MOD_AUTHOR "caranira2-sudo" CACHE STRING "Mod author")
set(MOD_VERSION "2.0.0" CACHE STRING "Mod version")
set(MOD_LIBRARY_NAME "screenstrench" CACHE STRING "Native library name")
set(MOD_MINECRAFT_VERSIONS "[\"1.26.*\"]" CACHE STRING "Minecraft versions")
set(MOD_ICON "" CACHE STRING "Optional icon")

include(FetchContent)

FetchContent_Declare(
    preloader_android
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG 0.2.2
    SOURCE_SUBDIR cmake/preloader-sdk
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

FetchContent_Declare(
    boost_pfr
    GIT_REPOSITORY https://github.com/boostorg/pfr.git
    GIT_TAG boost-1.88.0
)

FetchContent_Declare(
    magic_enum
    GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
    GIT_TAG v0.9.7
)

FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG 11.2.0
)

set(FMT_DOC OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
set(FMT_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(
    preloader_android
    nlohmann_json
    boost_pfr
    magic_enum
    fmt
)

FetchContent_GetProperties(preloader_android)
set(LEVI_PRELOADER_INCLUDE_DIR
    "${preloader_android_SOURCE_DIR}/include"
)

if(NOT ANDROID)
    message(STATUS "Android build required for ScreenStrench")
    return()
endif()

if(NOT DEFINED LEVI_PACKAGE_CONFIG_DIR)
    set(
        LEVI_PACKAGE_CONFIG_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/config"
        CACHE PATH "Config directory"
    )
endif()

if(NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a"
   AND NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "armeabi-v7a")
    message(FATAL_ERROR "Unsupported Android ABI")
endif()

if(NOT TARGET preloader)
    add_subdirectory(
        "${preloader_android_SOURCE_DIR}"
        "${CMAKE_BINARY_DIR}/_preloader_android"
    )
endif()

add_library(screenstrench SHARED
    src/main.cpp
    src/mod/MyMod.cpp
    src/mod/Config.cpp
)

target_include_directories(screenstrench PRIVATE
    src
    "${LEVI_PRELOADER_INCLUDE_DIR}"
)

find_library(log-lib log REQUIRED)

target_link_libraries(screenstrench PRIVATE
    ${log-lib}
    nlohmann_json::nlohmann_json
    Boost::pfr
    magic_enum::magic_enum
    fmt::fmt
    preloader
)

set_target_properties(screenstrench PROPERTIES
    OUTPUT_NAME "screenstrench"
)

target_link_options(screenstrench PRIVATE
    "-Wl,-z,max-page-size=16384"
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json.in"
    "${CMAKE_CURRENT_BINARY_DIR}/manifest.json"
    @ONLY
)

if(NOT CMAKE_STRIP)
    message(FATAL_ERROR "CMAKE_STRIP is required")
endif()

add_custom_command(TARGET screenstrench POST_BUILD
    COMMAND "${CMAKE_STRIP}" --strip-unneeded
        "$<TARGET_FILE:screenstrench>"
    VERBATIM
)

set(PACKAGE_ROOT "${CMAKE_CURRENT_BINARY_DIR}/package")
set(PACKAGE_MOD_DIR "${PACKAGE_ROOT}/screenstrench")
set(PACKAGE_FILE
    "${CMAKE_CURRENT_BINARY_DIR}/screenstrench-2.0.0-${CMAKE_ANDROID_ARCH_ABI}.levipack"
)

add_custom_target(levi_package
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${PACKAGE_ROOT}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${PACKAGE_MOD_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:screenstrench>"
        "${PACKAGE_MOD_DIR}/libscreenstrench.so"
    COMMAND "${CMAKE_COMMAND}" -E copy
        "${CMAKE_CURRENT_BINARY_DIR}/manifest.json"
        "${PACKAGE_MOD_DIR}/manifest.json"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${LEVI_PACKAGE_CONFIG_DIR}"
        "${PACKAGE_MOD_DIR}/config"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${PACKAGE_ROOT}"
        "${CMAKE_COMMAND}" -E tar cf "${PACKAGE_FILE}"
        --format=zip screenstrench
    DEPENDS screenstrench
    VERBATIM
)
