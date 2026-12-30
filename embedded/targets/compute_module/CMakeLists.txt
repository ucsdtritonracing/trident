if(EMBEDDED_PLATFORM STREQUAL "stm32")
    # Hijack the global project name temporarily
    set(ORIGINAL_PROJECT_NAME ${CMAKE_PROJECT_NAME})
    set(CMAKE_PROJECT_NAME embedded_target_cubemx)

    # Create the target that CubeMX will automatically populate
    add_library(${CMAKE_PROJECT_NAME} STATIC)

    # Include CubeMX's CMake. It will attach all sources and include paths to the
    # 'embedded_target_cubemx' target.
    add_subdirectory(cubemx/cmake/stm32cubemx)

    # Treat the generated CubeMX headers as system headers for everything that links
    # them. This allows clang-tidy to skip checking generated code. Requires CMake 3.25.
    set_target_properties(stm32cubemx PROPERTIES SYSTEM TRUE)

    # Restore the original project name
    set(CMAKE_PROJECT_NAME ${ORIGINAL_PROJECT_NAME})

    # Export the target's HAL headers and compile settings to STM32 platform libraries
    add_library(embedded_target_hal INTERFACE)
    target_link_libraries(embedded_target_hal INTERFACE stm32cubemx)

    # Export the linker script path for the executable to use later
    set(EMBEDDED_TARGET_LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/cubemx/STM32G474xx_FLASH.ld CACHE INTERNAL "Target Linker Script")
endif()

# The target library: the Target:: peripherals, wired for stm32 or simulated on host
add_library(embedded_target STATIC target_${EMBEDDED_PLATFORM}.cpp)
target_link_libraries(embedded_target PUBLIC platform_interface)

if(EMBEDDED_PLATFORM STREQUAL "stm32")
    # Peripheral instances and callbacks
    target_sources(embedded_target PRIVATE
        stm32/can.cpp
        stm32/i2c.cpp
        stm32/clock.cpp
    )
    # stm32g4xx_it.c in embedded_target_cubemx defines the interrupt handlers, which override the
    # weak defaults in the startup file. Nothing references that file directly, so the linker never
    # pulls it out of the static archive and the weak defaults are used instead. WHOLE_ARCHIVE
    # forces every object in the archive into the link. HAL_MspInit in stm32g4xx_hal_msp.c has the
    # same problem.
    target_link_libraries(embedded_target PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,embedded_target_cubemx>"
    )
endif()

target_link_libraries(embedded_target PRIVATE
    # Required implementation libraries
    can
    i2c
    clock
)
