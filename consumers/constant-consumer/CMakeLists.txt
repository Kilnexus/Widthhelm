cmake_minimum_required(VERSION 3.16)
project(IntegerRepresentationConsumer LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
include(CTest)

find_package(IntegerRepresentation 0.1.0 EXACT CONFIG REQUIRED)

add_executable(integer_consumer main.c)
target_link_libraries(integer_consumer PRIVATE IntegerRepresentation::IntegerRepresentation)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(integer_consumer PRIVATE
        -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
endif()
add_test(NAME consumer.integer COMMAND integer_consumer)
