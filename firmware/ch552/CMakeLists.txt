cmake_minimum_required(VERSION 3.13)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_C_COMPILER sdcc)
project(FakeKeyboardMouseCH552 C)

add_compile_options(--std-c11 --opt-code-size)
add_link_options(--code-size 0x3800 --iram-size 256 --xram-loc 0x0080
                 --xram-size 0x0380)
include_directories(../common)

function(add_firmware name)
  add_executable(${name} main.c)
  target_compile_definitions(${name} PRIVATE ${ARGN})
  add_custom_command(TARGET ${name} POST_BUILD
                     COMMAND makebin -p ${name}.ihx ${name}.bin)
endfunction()

add_firmware(fake_keyboard FKM_KEYBOARD)
add_firmware(fake_mouse FKM_MOUSE)
add_firmware(fake_keyboard_mouse FKM_KEYBOARD FKM_MOUSE)
