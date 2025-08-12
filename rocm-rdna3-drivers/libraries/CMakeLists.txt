# Optimized compute libraries build configuration

# Check for BLAS/LAPACK for reference implementations
find_package(BLAS)
find_package(LAPACK)

# ROCBlas RDNA3 optimizations
add_subdirectory(rocblas)

# MIOpen deep learning primitives  
add_subdirectory(miopen)

# ROCfft for audio processing
add_subdirectory(rocfft)

# RCCL for multi-GPU communication (if needed)
if(BUILD_MULTI_GPU_SUPPORT)
    add_subdirectory(rccl)
endif()

# Common library utilities
add_library(rdna3-common STATIC
    common/rdna3_kernel_utils.c
    common/rdna3_memory_utils.c
    common/rdna3_math_utils.c
    common/rdna3_optimization.c
)

target_include_directories(rdna3-common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/include
)

# Installation
install(TARGETS rdna3-common
    ARCHIVE DESTINATION lib
)

install(DIRECTORY common/include/ DESTINATION include/rocm-rdna3/common
    FILES_MATCHING PATTERN "*.h"
)