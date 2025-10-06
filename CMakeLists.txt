cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Include the Pico SDK
include(pico_sdk_import.cmake)

project(LAY-004-01 C CXX ASM)

# Initialize the Pico SDK
pico_sdk_init()

# Create the executable
add_executable(LAY-004-01
    LAY-004-01.c
)

# Generate PIO header from .pio file (use the corrected version)
pico_generate_pio_header(LAY-004-01 ${CMAKE_CURRENT_LIST_DIR}/LAY-004-01.pio)

# Add the standard include files to the build
target_include_directories(LAY-004-01 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Link libraries
target_link_libraries(LAY-004-01 
    pico_stdlib
    hardware_pio
)

# Conditional stdio setup based on DEBUG flag
if(DEFINED DEBUG_BUILD AND DEBUG_BUILD)
    # Enable USB output for debugging
    pico_enable_stdio_usb(LAY-004-01 1)
    pico_enable_stdio_uart(LAY-004-01 0)
    target_compile_definitions(LAY-004-01 PRIVATE DEBUG)
    message(STATUS "Debug build: USB stdio enabled")
else()
    # Disable stdio for production
    pico_enable_stdio_usb(LAY-004-01 0)
    pico_enable_stdio_uart(LAY-004-01 0)
    message(STATUS "Production build: stdio disabled")
endif()

# Create map/bin/hex/uf2 files
pico_add_extra_outputs(LAY-004-01)

# Compiler options for optimization and performance
target_compile_options(LAY-004-01 PRIVATE
    -O2                    # Optimization level 2
    -Wall                  # Enable warnings
    -Wextra                # Extra warnings
)
