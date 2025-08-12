# AMDGPU compute extensions

# This directory contains the kernel module sources
# The actual compilation is handled by the parent kernel/CMakeLists.txt
# using the kernel's build system

# List of source files for this module
set(AMDGPU_COMPUTE_SOURCES
    amdgpu_compute_main.c
    rdna3_device_detection.c
    rdna3_device_init.c
    amdgpu_compute_queue.c
    amdgpu_compute_memory.c
)

# Headers
set(AMDGPU_COMPUTE_HEADERS
    rdna3_device_ids.h
)

# Install headers for development
install(FILES ${AMDGPU_COMPUTE_HEADERS}
    DESTINATION include/rocm-rdna3/kernel
)

# Add to parent's source list
set(KERNEL_MODULE_SOURCES ${KERNEL_MODULE_SOURCES} ${AMDGPU_COMPUTE_SOURCES} PARENT_SCOPE)