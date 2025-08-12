# Framework integration layers build configuration

# PyTorch integration
find_package(Python3 COMPONENTS Interpreter Development)
if(Python3_FOUND)
    add_subdirectory(pytorch)
else()
    message(WARNING "Python3 not found. PyTorch integration will not be built.")
endif()

# TensorFlow integration (if ROCm TensorFlow is available)
if(ROCM_INCLUDE_DIR)
    add_subdirectory(tensorflow)
endif()

# CUDA compatibility layer
add_subdirectory(compatibility)

# HIP integration (should always be available with ROCm)
if(ROCM_INCLUDE_DIR)
    add_subdirectory(hip)
endif()