# SPDX-License-Identifier: Apache-2.0
add_library(tubular_sage STATIC tubular_sage.c)
add_library(tubular::sage ALIAS tubular_sage)
target_link_libraries(tubular_sage PUBLIC tubular::core)
target_include_directories(tubular_sage PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(tubular_sage SYSTEM PUBLIC "${TUBULAR_SAGE_INCLUDE_DIR}")
set_target_properties(tubular_sage PROPERTIES
    C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
if(MSVC)
    target_compile_options(tubular_sage PRIVATE /W4 /WX)
else()
    target_compile_options(tubular_sage PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
