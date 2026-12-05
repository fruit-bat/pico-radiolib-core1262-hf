cmake_minimum_required(VERSION 3.18)

# Pull in SDK (must be before project)
include(pico_sdk_import.cmake)

project(pico-sx1262-hx C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the SDK
pico_sdk_init()

add_compile_options(
    -Wall
    -Wno-unused-function
)

set(RADIOLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../RadioLib" CACHE PATH "RadioLib checkout")
add_subdirectory("${RADIOLIB_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/RadioLib")

# Build options:
#   -DRADIO_TXPOWER_DBM=-9     TX power in dBm (-9 to +22, default 7)
#   -DRADIO_DEBUG=ON           RadioLib's own debug output (state changes,
#                              errors, packet details) on the USB serial
#   -DRADIO_DEBUG_SPI=ON       also every SPI transaction (very verbose)
set(RADIO_TXPOWER_DBM 7 CACHE STRING "TX power in dBm (-9 to +22)")
option(RADIO_DEBUG "Enable RadioLib debug output" OFF)
option(RADIO_DEBUG_SPI "Enable RadioLib SPI trace" OFF)

# The debug switches change RadioLib's headers, so the library and the
# sketches must see the same values: PUBLIC passes them on to both.
if(RADIO_DEBUG)
    target_compile_definitions(RadioLib PUBLIC RADIOLIB_DEBUG_BASIC=1 RADIOLIB_DEBUG_PROTOCOL=1)
endif()
if(RADIO_DEBUG_SPI)
    target_compile_definitions(RadioLib PUBLIC RADIOLIB_DEBUG_SPI=1)
endif()

set(SOURCES
    "${RADIOLIB_DIR}/src/hal/RPiPico/PicoHal.cpp"
    setup.cpp
)

add_executable(${PROJECT_NAME}-tx
    main-tx.cpp
    ${SOURCES}
)

add_executable(${PROJECT_NAME}-rx
    main-rx.cpp
    ${SOURCES}
)

set(TARGETS ${PROJECT_NAME}-tx ${PROJECT_NAME}-rx)

foreach(proj ${TARGETS})
    target_compile_definitions(${proj} PUBLIC RADIOLIB_BUILD_RPI_PICO RADIO_TXPOWER_DBM=${RADIO_TXPOWER_DBM})

    # Pull in common dependencies
    target_link_libraries(${proj} pico_stdlib hardware_spi hardware_gpio hardware_timer pico_multicore hardware_pwm RadioLib)

    pico_enable_stdio_usb(${proj} 1)
    pico_enable_stdio_uart(${proj} 0)

    # Create map/bin/hex file etc.
    pico_add_extra_outputs(${proj})    
endforeach(proj in ${TARGETS})


