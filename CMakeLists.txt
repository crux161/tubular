# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.21)
project(Tubular VERSION 0.1.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(_tubular_dev_default OFF)
set(_tubular_test_default OFF)
if(PROJECT_IS_TOP_LEVEL)
    set(_tubular_dev_default ON)
    if(NOT CMAKE_CROSSCOMPILING)
        set(_tubular_test_default ON)
    endif()
endif()
option(TUBULAR_BUILD_TESTS "Build native tests and boundary checks" ${_tubular_test_default})
option(TUBULAR_BUILD_SAMPLES "Build the core embedded-asset sample" ${_tubular_dev_default})
option(TUBULAR_BUILD_HEADER_CHECKS "Parse public headers as strict C99 and C++17" ${_tubular_dev_default})
option(TUBULAR_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
set(TUBULAR_SAGE_INCLUDE_DIR "" CACHE PATH "Optional real SAGE include directory (no SAGE link)")

if(TUBULAR_SANITIZERS)
    if(MSVC OR NOT CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CROSSCOMPILING)
        message(FATAL_ERROR "TUBULAR_SANITIZERS requires a native Clang or GCC build")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_subdirectory(modules/tubular_core)
if(TUBULAR_SAGE_INCLUDE_DIR)
    if(NOT EXISTS "${TUBULAR_SAGE_INCLUDE_DIR}/sage/sage_platform.h")
        message(FATAL_ERROR "TUBULAR_SAGE_INCLUDE_DIR must contain sage/sage_platform.h")
    endif()
    add_subdirectory(adapters/sage)
endif()

function(tubular_strict target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX "$<$<COMPILE_LANGUAGE:CXX>:/permissive->")
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror
            "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")
    endif()
endfunction()

if(TUBULAR_BUILD_HEADER_CHECKS OR TUBULAR_BUILD_TESTS)
    enable_language(CXX)
    # Object targets parse headers even during a KUMO cross-build, without
    # accidentally executing a target program on the build host.
    add_library(tubular_headers_c99 OBJECT tests/headers.c)
    add_library(tubular_headers_cpp17 OBJECT tests/headers.cpp)
    foreach(target tubular_headers_c99 tubular_headers_cpp17)
        target_link_libraries(${target} PRIVATE tubular::core)
        tubular_strict(${target})
    endforeach()
endif()

if(TUBULAR_BUILD_SAMPLES)
    add_executable(tubular_core_sample samples/core/main.c)
    target_link_libraries(tubular_core_sample PRIVATE tubular::core)
    tubular_strict(tubular_core_sample)
endif()

if(TUBULAR_BUILD_TESTS)
    if(CMAKE_CROSSCOMPILING)
        message(FATAL_ERROR "Native CTest execution is disabled for cross builds; use TUBULAR_BUILD_TESTS=OFF")
    endif()
    enable_testing()
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    add_executable(tubular_core_test tests/core_test.c)
    target_link_libraries(tubular_core_test PRIVATE tubular::core)
    tubular_strict(tubular_core_test)
    add_test(NAME tubular_core COMMAND tubular_core_test)

    # Compile production bridge source against contract mocks, never link SAGE.
    add_executable(tubular_sage_test tests/sage_test.c adapters/sage/tubular_sage.c)
    target_include_directories(tubular_sage_test PRIVATE tests/mocks adapters/sage)
    target_link_libraries(tubular_sage_test PRIVATE tubular::core)
    tubular_strict(tubular_sage_test)
    add_test(NAME tubular_sage_mocks COMMAND tubular_sage_test)

    foreach(lang c99 cpp17)
        add_executable(tubular_headers_${lang}_test $<TARGET_OBJECTS:tubular_headers_${lang}>)
        target_link_libraries(tubular_headers_${lang}_test PRIVATE tubular::core)
        add_test(NAME tubular_headers_${lang} COMMAND tubular_headers_${lang}_test)
    endforeach()
    if(TUBULAR_BUILD_SAMPLES)
        add_test(NAME tubular_core_sample COMMAND tubular_core_sample)
    endif()
    add_test(NAME tubular_boundary COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_boundaries.py"
        --root "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME tubular_boundary_negative COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/boundary_test.py")
    add_custom_target(tubular_boundary_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_boundaries.py"
            --root "${CMAKE_CURRENT_SOURCE_DIR}"
        VERBATIM)
endif()
