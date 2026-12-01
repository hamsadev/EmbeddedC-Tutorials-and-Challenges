cmake_minimum_required(VERSION 3.16)
project(EmbeddedCTutorials C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

# Global strict compiler flags shared across all modules
add_library(strict_c_flags INTERFACE)
target_compile_options(strict_c_flags INTERFACE
    -std=c11
    -Wall
    -Wextra
    -Werror
    -Wconversion
    -pedantic
)

if(MINGW)
    target_compile_definitions(strict_c_flags INTERFACE __USE_MINGW_ANSI_STDIO=1)
endif()

# Register a single-file example executable
function(add_module_example target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE strict_c_flags)
    set_property(GLOBAL APPEND PROPERTY EMBEDDED_C_EXAMPLES ${target_name})
endfunction()

# Register a unit test executable with CTest
function(add_module_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name} PRIVATE strict_c_flags)
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

add_subdirectory(modules/01-code-quality)
add_subdirectory(modules/02-memory-and-pointers)
add_subdirectory(modules/03-advanced-pointers)
add_subdirectory(modules/04-structured-data)
add_subdirectory(modules/05-bitwise-and-registers)
add_subdirectory(modules/06-serialization)
add_subdirectory(modules/07-modular-c-and-qualifiers)
add_subdirectory(modules/08-interrupts-atomicity-and-timing)
add_subdirectory(modules/09-hal-and-drivers)
add_subdirectory(modules/10-semi-oop-and-library-design)
add_subdirectory(modules/11-callbacks-and-polymorphic-drivers)
add_subdirectory(modules/12-events-logger-and-architecture)
