cmake_minimum_required(VERSION 3.17)

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(PICO_BOARD pico2_w CACHE STRING "Board type")
set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR} CACHE STRING "Additional board header directories")
include(pico_sdk_import.cmake)

project(controller)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Export compile commands for IDE IntelliSense (clangd / VS Code)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

#------------------------------------------------------------------------
#--- embedded lua to c include

find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_custom_command(
        OUTPUT
            ${CMAKE_SOURCE_DIR}/src/eee/resource/lib_lua.h
            ${CMAKE_SOURCE_DIR}/src/eee/resource/lib_lua.cpp
        COMMAND
            ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/embed.py ${CMAKE_SOURCE_DIR}/src/eee/lua/lib.lua ${CMAKE_SOURCE_DIR}/src/eee/resource
        DEPENDS
            ${CMAKE_SOURCE_DIR}/src/eee/lua/lib.lua
)

add_custom_target(embedded_resources DEPENDS ${CMAKE_SOURCE_DIR}/src/eee/lua/lib.lua)

add_executable(controller
  src/controller.cpp

  src/device_lua.cpp
  src/device.cpp
  src/neoX/neoX.cpp
  src/eee/eee.cpp
  src/eee/repl.cpp
  src/eee/vm.cpp
  src/eee/midi.cpp
  src/eee/fs.c
  src/eee/serial.c

  src/flash.c
  src/usb/usb_descriptors.cpp
  src/eee/resource/lib_lua.cpp
)

# Build defines
target_compile_definitions(controller PRIVATE
    LUA_COMPAT_5_2
    LUA_USE_C89
    USE_TINYUSB=1
    BOARDTYPE=1   # must be number - options are:  1=PICO, FUTURE SUPPORTED BOARDS
)

target_include_directories(controller PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/eee
    ${CMAKE_SOURCE_DIR}/src/usb
    ${CMAKE_SOURCE_DIR}/src/lua

)
target_include_directories(controller PUBLIC ${CMAKE_CURRENT_LIST_DIR})

# add littleFS, built as separate static library
set(LFS_INCLUDES
    ${CMAKE_SOURCE_DIR}/src/littlefs
)
set(LFS_SOURCES
    ${CMAKE_SOURCE_DIR}/src/littlefs/lfs.c
	${CMAKE_SOURCE_DIR}/src/littlefs/lfs_util.c
)
add_library(lfs STATIC
    ${LFS_SOURCES}
)
target_include_directories(lfs PUBLIC
    ${LFS_INCLUDES}
)
target_compile_options(lfs PRIVATE -Wall -Wextra -Wpedantic -Wno-unused-function)
target_include_directories(controller PRIVATE ${LFS_INCLUDES})
target_link_libraries(controller PRIVATE lfs)

add_subdirectory(src/lua)
target_link_libraries(controller PRIVATE lua)

target_link_libraries(controller PUBLIC
  pico_cyw43_arch_none
  pico_multicore
  pico_printf
  pico_stdlib
  hardware_i2c
  tinyusb_board
  tinyusb_device
)

pico_enable_stdio_usb(controller 0)
pico_enable_stdio_uart(controller 0)

pico_add_extra_outputs(controller)
