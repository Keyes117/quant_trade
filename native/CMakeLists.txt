cmake_minimum_required(VERSION 3.24)
project(quant_trade_native LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(QUANT_TRADE_BUILD_PYTHON "Build pybind11 module quant_trade_native" OFF)
option(QUANT_TRADE_BUILD_TESTS "Build native smoke tests" ON)

add_library(quant_trade_core STATIC
  src/core/clock.cpp
  src/core/bus.cpp
  src/core/component.cpp
)
target_include_directories(quant_trade_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
  target_compile_options(quant_trade_core PRIVATE /W4 /permissive-)
else()
  target_compile_options(quant_trade_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(QUANT_TRADE_BUILD_TESTS)
  enable_testing()
  add_executable(test_native_types tests/test_types.cpp)
  target_link_libraries(test_native_types PRIVATE quant_trade_core)
  add_test(NAME native_types COMMAND test_native_types)
endif()

if(QUANT_TRADE_BUILD_PYTHON)
  include(FetchContent)
  FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG v2.13.6
  )
  FetchContent_MakeAvailable(pybind11)
  pybind11_add_module(quant_trade_native bindings/python/module.cpp)
  target_link_libraries(quant_trade_native PRIVATE quant_trade_core)
endif()
