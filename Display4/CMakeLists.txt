# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Display4 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(Display4 main.c ssd1306_128x32_display.c Text.c ProgressBar.c)

pico_generate_pio_header(Display4 ${CMAKE_CURRENT_LIST_DIR}/SPI.pio)

pico_set_program_name(Display4 "Display4")
pico_set_program_version(Display4 "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Display4 1)
pico_enable_stdio_usb(Display4 0)

# Add the standard library to the build
target_link_libraries(Display4
        pico_stdlib
        hardware_pio
        hardware_dma    
        hardware_adc
)

# Add the standard include files to the build
target_include_directories(Display4 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(Display4)

