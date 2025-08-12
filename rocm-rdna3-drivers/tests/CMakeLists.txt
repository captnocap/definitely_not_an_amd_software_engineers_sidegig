# Comprehensive test suites build configuration

# Enable CTest
enable_testing()

# Find test frameworks
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(CHECK check)
endif()

# Unit tests
add_subdirectory(unit)

# Integration tests  
add_subdirectory(integration)

# Performance benchmarks
add_subdirectory(performance)

# Stability tests
add_subdirectory(stability)

# Test utilities library
add_library(rdna3-test-utils STATIC
    common/test_utils.c
    common/mock_hardware.c
    common/test_fixtures.c
)

target_include_directories(rdna3-test-utils PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/include
)

# Python test runner (if Python is available)
if(Python3_FOUND)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/run_tests.py.in
        ${CMAKE_CURRENT_BINARY_DIR}/run_tests.py
        @ONLY
    )
    
    # Add Python test target
    add_custom_target(python_tests
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/run_tests.py
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Running Python integration tests"
    )
endif()

# Coverage target (if gcov is available)
find_program(GCOV_PATH gcov)
if(GCOV_PATH AND ENABLE_DEBUG)
    add_custom_target(coverage
        COMMAND lcov --capture --directory . --output-file coverage.info
        COMMAND lcov --remove coverage.info '/usr/*' --output-file coverage.info
        COMMAND lcov --list coverage.info
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Generating code coverage report"
    )
endif()