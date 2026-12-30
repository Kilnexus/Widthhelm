cmake_minimum_required(VERSION 3.16)
project(IntegerRepresentation VERSION 0.1.0 LANGUAGES C)

# This repository is named Widthhelm.  The CMake package, target, header path
# and C symbol names retain the IntegerRepresentation 0.1.0 interface.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(IntegerRepresentation STATIC src/representation.c)
add_library(IntegerRepresentation::IntegerRepresentation ALIAS IntegerRepresentation)
target_compile_features(IntegerRepresentation PUBLIC c_std_11)
target_include_directories(IntegerRepresentation PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(IntegerRepresentation PRIVATE
        -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(integer_representation_test tests/test_representation.c)
        target_link_libraries(integer_representation_test PRIVATE
            IntegerRepresentation::IntegerRepresentation)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(integer_representation_test PRIVATE
                -Wall -Wextra -Wpedantic -Werror -pedantic-errors)
        endif()
        add_test(NAME integer_representation.test COMMAND integer_representation_test)
    endif()
endif()

set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/IntegerRepresentation")
install(TARGETS IntegerRepresentation EXPORT IntegerRepresentationTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(FILES include/integer-representation/representation.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/integer-representation")
install(EXPORT IntegerRepresentationTargets NAMESPACE IntegerRepresentation::
    DESTINATION "${package_dir}")
configure_package_config_file(cmake/IntegerRepresentationConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/IntegerRepresentationConfig.cmake"
    INSTALL_DESTINATION "${package_dir}")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/IntegerRepresentationConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY ExactVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/IntegerRepresentationConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/IntegerRepresentationConfigVersion.cmake"
    DESTINATION "${package_dir}")
