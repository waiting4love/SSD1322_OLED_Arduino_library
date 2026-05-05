cmake_minimum_required(VERSION 3.20)
project(SSD1322 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ssd1322 STATIC
    src/SSD1322_HW_Driver.cpp
    src/SSD1322_API.cpp
    src/SSD1322_GFX.cpp
    src/SSD1322.cpp
)

target_include_directories(ssd1322 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ssd1322 PUBLIC gpiod)

add_subdirectory(example/pi)
