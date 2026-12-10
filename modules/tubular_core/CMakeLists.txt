# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.21)
project(tubular_core VERSION 0.1.0 LANGUAGES C)

# Checked-in standalone build; consuming this directory needs only a C compiler.
add_library(tubular_core STATIC src/core.c src/hash.c)
add_library(tubular::core ALIAS tubular_core)
set_target_properties(tubular_core PROPERTIES
    C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO
    C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
target_include_directories(tubular_core PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_include_directories(tubular_core SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/xxhash")
if(MSVC)
    target_compile_options(tubular_core PRIVATE /W4 /WX)
else()
    target_compile_options(tubular_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
