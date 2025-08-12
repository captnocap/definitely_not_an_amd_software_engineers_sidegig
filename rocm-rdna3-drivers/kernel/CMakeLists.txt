# Kernel modules build configuration
# This handles building kernel modules using the kernel's build system

set(KERNEL_MODULE_SOURCES
    amdgpu-compute/amdgpu_compute_main.c
    amdgpu-compute/amdgpu_compute_queue.c
    amdgpu-compute/amdgpu_compute_memory.c
    rdna3-hal/rdna3_device.c
    rdna3-hal/rdna3_compute_units.c
    rdna3-hal/rdna3_memory.c
    memory-mgmt/rdna3_memory_pool.c
    memory-mgmt/rdna3_memory_alloc.c
)

# Create kernel module Makefile
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/Makefile.in
    ${CMAKE_CURRENT_BINARY_DIR}/Makefile
    @ONLY
)

# Custom target to build kernel modules
add_custom_target(kernel_modules ALL
    COMMAND ${CMAKE_MAKE_PROGRAM} -C ${KERNEL_DIR} M=${CMAKE_CURRENT_BINARY_DIR} modules
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Building kernel modules"
    VERBATIM
)

# Installation of kernel modules
install(CODE "
    execute_process(
        COMMAND ${CMAKE_MAKE_PROGRAM} -C ${KERNEL_DIR} M=${CMAKE_CURRENT_BINARY_DIR} modules_install
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )
")

# Clean target
add_custom_target(kernel_clean
    COMMAND ${CMAKE_MAKE_PROGRAM} -C ${KERNEL_DIR} M=${CMAKE_CURRENT_BINARY_DIR} clean
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Cleaning kernel modules"
)

# Add subdirectories for organization
add_subdirectory(amdgpu-compute)
add_subdirectory(rdna3-hal)
add_subdirectory(memory-mgmt)