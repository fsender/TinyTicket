cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
add_compile_options(-Wno-format)
add_compile_options(-Wno-ignored-qualifiers)
add_compile_options(-Wno-attributes)
add_compile_options(-Wno-unused-function)
add_compile_options(-Wno-narrowing)
add_compile_options(-Wno-maybe-uninitialized)
add_compile_options(-Wno-missing-field-initializers)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-overloaded-virtual")
set(compile_options ${compile_options} 
  "-DCORE_DEBUG_LEVEL=2"
  "-DARDUINO_USB_MODE=1"
  "-DARDUINO_USB_CDC_ON_BOOT=1"
  "-DBOARD_HAS_PSRAM=1" 
  "-DPSRAM_SIZE_KB=8192"
)
project(TinyTicket)
