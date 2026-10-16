cmake_minimum_required(VERSION 3.16)
project(vhlibbitptr VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version_bitptr.h"
)

add_library(vhlib_bitptr INTERFACE)

target_sources(vhlib_bitptr INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/vhlibbitptr.hpp
)

target_include_directories(vhlib_bitptr INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)
