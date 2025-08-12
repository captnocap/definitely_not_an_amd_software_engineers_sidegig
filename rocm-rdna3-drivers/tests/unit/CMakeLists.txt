# Unit tests build configuration

# Find check framework if available
if(CHECK_FOUND)
    include_directories(${CHECK_INCLUDE_DIRS})
    link_directories(${CHECK_LIBRARY_DIRS})
endif()

# Device detection tests
add_executable(test_device_detection
    test_device_detection.c
)

# Link with test utilities
target_link_libraries(test_device_detection
    rdna3-test-utils
)

if(CHECK_FOUND)
    target_link_libraries(test_device_detection ${CHECK_LIBRARIES})
endif()

# Add test to CTest
add_test(NAME device_detection COMMAND test_device_detection)

# Memory management tests (placeholder)
add_executable(test_memory_management
    test_memory_management.c
)

target_link_libraries(test_memory_management
    rdna3-test-utils
)

add_test(NAME memory_management COMMAND test_memory_management)

# Queue management tests (placeholder)
add_executable(test_queue_management
    test_queue_management.c
)

target_link_libraries(test_queue_management
    rdna3-test-utils
)

add_test(NAME queue_management COMMAND test_queue_management)

# Set test properties
set_tests_properties(device_detection PROPERTIES
    TIMEOUT 30
    LABELS "unit;device"
)

set_tests_properties(memory_management PROPERTIES
    TIMEOUT 30
    LABELS "unit;memory"
)

set_tests_properties(queue_management PROPERTIES
    TIMEOUT 30
    LABELS "unit;queue"
)