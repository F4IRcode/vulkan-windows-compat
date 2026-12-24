cmake_minimum_required(VERSION 3.24)

project(vulkan_windows_compat VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)

add_executable(vwc-probe
    src/vwc_probe.cpp
)

target_include_directories(vwc-probe PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(vwc-probe PRIVATE Vulkan::Vulkan)

if (WIN32)
    target_compile_definitions(vwc-probe PRIVATE VWC_PLATFORM_WINDOWS=1)
endif()

if (MSVC)
    target_compile_options(vwc-probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(vwc-probe PRIVATE -Wall -Wextra -Wpedantic)
endif()
