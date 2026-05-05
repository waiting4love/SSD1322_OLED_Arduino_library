add_executable(ssd1322_demo main.cpp)

target_link_libraries(ssd1322_demo PRIVATE ssd1322)

target_include_directories(ssd1322_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/Fonts
)
