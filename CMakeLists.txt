cmake_minimum_required(VERSION 3.16)
project(vhlibbitptr VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CMakePackageConfigHelpers)

option(BUILD_TESTS "Build tests" ON)
option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

enable_testing()

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated/vhlibbitptr")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version_bitptr.h"
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/vhlibbitptr/version_bitptr.h"
)

# Main static library
add_library(vhlib_bitptr STATIC
    src/mods/VHBitPtr/VHBitPtr.cpp
)

target_compile_features(vhlib_bitptr PUBLIC cxx_std_17)

target_include_directories(vhlib_bitptr
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/mods/VHBitPtr>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:include>
)

# Install targets
install(TARGETS vhlib_bitptr
    EXPORT vhlibbitptr-targets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES
    src/mods/VHBitPtr/VHBitPtr.hpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/vhlibbitptr/version_bitptr.h"
    DESTINATION include/vhlibbitptr
)

install(FILES
    src/vhlibbitptr.hpp
    DESTINATION include
)

install(EXPORT vhlibbitptr-targets
    FILE vhlibbitptr-config.cmake
    DESTINATION lib/cmake/vhlibbitptr
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/vhlibbitptr-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/vhlibbitptr-config-version.cmake"
    DESTINATION lib/cmake/vhlibbitptr
)

install(FILES
    LICENSE
    README.md
    DESTINATION share/doc/vhlibbitptr
)

# Tests
if(BUILD_TESTS)
    add_subdirectory(testcases)
endif()
