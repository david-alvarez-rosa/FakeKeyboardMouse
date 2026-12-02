cmake_minimum_required(VERSION 3.13)

include(../../lib/pico-sdk/pico_sdk_init.cmake)
project(FakeKeyboardMouse)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

option(FKM_STICK "Build for the custom USB-A stick" OFF)
if(FKM_STICK)
  add_compile_definitions(FKM_BUTTON_PIN=24)
  set(suffix _stick)
endif()

foreach(name fake_keyboard fake_mouse fake_keyboard_mouse)
  set(target ${name}${suffix})
  add_executable(${target} src/${name}.cpp src/usb_descriptors.cpp)
  target_include_directories(${target} PRIVATE include ../common)
  target_link_libraries(${target} PRIVATE pico_stdlib pico_unique_id
                                          tinyusb_device tinyusb_board)
  pico_add_extra_outputs(${target})
endforeach()
