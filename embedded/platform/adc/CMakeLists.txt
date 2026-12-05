# The interface that contains only abstract types
# Headers are included by their full path from the embedded directory
add_library(adc_interface INTERFACE)
target_link_libraries(adc_interface INTERFACE embedded_includes)

# The concrete implementation library of the interface, chosen by platform
add_library(adc STATIC adc_${EMBEDDED_PLATFORM}.cpp)
target_link_libraries(adc PUBLIC adc_interface)

if(EMBEDDED_PLATFORM STREQUAL "host")
    # Link third party host packages
    target_link_libraries(adc PUBLIC
        cppzmq
    )
elseif(EMBEDDED_PLATFORM STREQUAL "stm32")
    # Link the STM32 HAL provided by the selected target
    target_link_libraries(adc PUBLIC
        embedded_target_hal
    )
endif()
