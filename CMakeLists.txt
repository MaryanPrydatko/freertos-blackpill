cmake_minimum_required(VERSION 3.23)

project(FreeRTOSBlackPill LANGUAGES C CXX ASM)

# writes build/compile_commands.json so the editor (clangd) finds the include paths
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Reuse the CODESat hal: startup code, ST headers, GPIO and I2C classes.
set(CODESAT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../codesat-git" CACHE PATH "Folder that contains the CODESat repositories")
add_subdirectory(${CODESAT_ROOT}/hal hal)

# The kernel needs a target called freertos_config that points at FreeRTOSConfig.h.
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE config)
target_link_libraries(freertos_config INTERFACE hal_cmsis) # config includes stm32f4xx.h

# Port = the chip-specific part of FreeRTOS (context switch, tick). Heap 4 = malloc/free with merging.
set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "" FORCE)
set(FREERTOS_HEAP 4 CACHE STRING "" FORCE)
add_subdirectory(vendor/FreeRTOS-Kernel)

add_executable(app
    src/main.cpp
    src/runtime.cpp
)
target_link_libraries(app PRIVATE hal_startup hal freertos_kernel)
set_target_properties(app PROPERTIES SUFFIX ".elf")

# Same link setup as obc-fw: ST startup code, our memory layout, print RAM/flash use.
target_link_options(app PRIVATE
    -nostartfiles
    --specs=nosys.specs
    "-T${CMAKE_CURRENT_SOURCE_DIR}/ld/stm32f411ceu6.ld"
    -Wl,--print-memory-usage
)
set_property(TARGET app APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ld/stm32f411ceu6.ld")
