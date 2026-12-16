# ---------------------------------------------------------------------------------------- //
#   testcases/CMakeLists.txt                                                               //
# ---------------------------------------------------------------------------------------- //
#   Build configuration for VHBitPtr tests                                                 //
# ---------------------------------------------------------------------------------------- //

if(NOT TARGET vhlib_bitptr)
    find_package(vhlibbitptr CONFIG REQUIRED)
endif()

enable_testing()

# Collect all test sources
file(GLOB TEST_SOURCES "test_*.cpp")

# Create executable for each test
foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)

    add_executable(${test_name} ${test_src})

    target_include_directories(${test_name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/common
    )

    target_link_libraries(${test_name} PRIVATE vhlib_bitptr)

    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# Custom target to run all tests
add_custom_target(run_all_tests
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running all VHBitPtr tests"
)
