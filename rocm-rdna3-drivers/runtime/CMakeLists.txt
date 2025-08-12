# ROCm runtime extensions build configuration

# Runtime library sources
set(RUNTIME_SOURCES
    device/rdna3_device_discovery.c
    device/rdna3_device_management.c
    context/rdna3_context.c
    context/rdna3_multi_gpu.c
    queue/rdna3_compute_queue.c
    queue/rdna3_queue_scheduler.c
    memory/rdna3_runtime_memory.c
    memory/rdna3_memory_transfer.c
    kernel/rdna3_kernel_execution.c
    kernel/rdna3_kernel_compiler.c
    sync/rdna3_events.c
    sync/rdna3_synchronization.c
)

# Create runtime library
add_library(rocm-rdna3-runtime SHARED ${RUNTIME_SOURCES})

# Link with system libraries
target_link_libraries(rocm-rdna3-runtime
    pthread
    dl
)

# ROCm integration if available
if(ROCM_INCLUDE_DIR)
    target_link_directories(rocm-rdna3-runtime PRIVATE ${ROCM_ROOT}/lib)
    target_link_libraries(rocm-rdna3-runtime
        hip_hcc
        hsa-runtime64
    )
endif()

# Set library properties
set_target_properties(rocm-rdna3-runtime PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    PUBLIC_HEADER "include/rdna3_runtime.h"
)

# Installation
install(TARGETS rocm-rdna3-runtime
    LIBRARY DESTINATION lib
    PUBLIC_HEADER DESTINATION include
)

# Install additional headers
install(DIRECTORY include/ DESTINATION include/rocm-rdna3
    FILES_MATCHING PATTERN "*.h"
)

# Subdirectories
add_subdirectory(device)
add_subdirectory(context)
add_subdirectory(queue)
add_subdirectory(memory)
add_subdirectory(kernel)
add_subdirectory(sync)