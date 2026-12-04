# The interface that contains only abstract clock types
add_library(clock_interface INTERFACE)
target_link_libraries(clock_interface INTERFACE core)

add_library(clock clock_${EMBEDDED_PLATFORM}.cpp)
target_link_libraries(clock PUBLIC clock_interface)
if(EMBEDDED_PLATFORM STREQUAL "stm32")
    target_link_libraries(clock PUBLIC embedded_target_hal)
endif()
