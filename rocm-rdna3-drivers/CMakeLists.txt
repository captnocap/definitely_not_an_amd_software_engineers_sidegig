cmake_minimum_required(VERSION 3.16)
project(rocm-rdna3-drivers VERSION 1.0.0 LANGUAGES C CXX)

# Set C and C++ standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build configuration
option(BUILD_KERNEL_MODULES "Build kernel modules" ON)
option(BUILD_RUNTIME "Build ROCm runtime extensions" ON)
option(BUILD_LIBRARIES "Build optimized compute libraries" ON)
option(BUILD_INTEGRATION "Build framework integration layers" ON)
option(BUILD_TOOLS "Build debugging and profiling tools" ON)
option(BUILD_TESTS "Build test suites" ON)
option(ENABLE_DEBUG "Enable debug symbols and logging" OFF)

# Compiler flags
if(ENABLE_DEBUG)
    set(CMAKE_BUILD_TYPE Debug)
    add_compile_definitions(DEBUG=1)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -O0 -Wall -Wextra")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -Wall -Wextra")
else()
    set(CMAKE_BUILD_TYPE Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -DNDEBUG")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")
endif()

# Find required packages
find_package(PkgConfig REQUIRED)

# Kernel build detection
execute_process(
    COMMAND uname -r
    OUTPUT_VARIABLE KERNEL_RELEASE
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

set(KERNEL_DIR "/lib/modules/${KERNEL_RELEASE}/build")
if(NOT EXISTS ${KERNEL_DIR})
    message(WARNING "Kernel headers not found at ${KERNEL_DIR}. Kernel modules will not be built.")
    set(BUILD_KERNEL_MODULES OFF)
endif()

# ROCm detection
find_path(ROCM_INCLUDE_DIR
    NAMES hip/hip_runtime.h
    PATHS /opt/rocm/include
    NO_DEFAULT_PATH
)

if(ROCM_INCLUDE_DIR)
    message(STATUS "Found ROCm at: ${ROCM_INCLUDE_DIR}")
    set(ROCM_ROOT "/opt/rocm")
else()
    message(WARNING "ROCm not found. Some components may not build correctly.")
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
if(ROCM_INCLUDE_DIR)
    include_directories(${ROCM_INCLUDE_DIR})
endif()

# Subdirectories
if(BUILD_KERNEL_MODULES)
    add_subdirectory(kernel)
endif()

if(BUILD_RUNTIME)
    add_subdirectory(runtime)
endif()

if(BUILD_LIBRARIES)
    add_subdirectory(libraries)
endif()

if(BUILD_INTEGRATION)
    add_subdirectory(integration)
endif()

if(BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

add_subdirectory(scripts)

# Installation
install(DIRECTORY docs/ DESTINATION share/doc/rocm-rdna3-drivers)

# Package configuration
set(CPACK_PACKAGE_NAME "rocm-rdna3-drivers")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ROCm drivers for consumer RDNA3 GPUs")
set(CPACK_PACKAGE_VENDOR "Definitely Not AMD")
set(CPACK_GENERATOR "DEB;RPM;TGZ")

include(CPack)

# Print configuration summary
message(STATUS "")
message(STATUS "ROCm RDNA3 Drivers Configuration Summary:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Kernel modules: ${BUILD_KERNEL_MODULES}")
message(STATUS "  Runtime: ${BUILD_RUNTIME}")
message(STATUS "  Libraries: ${BUILD_LIBRARIES}")
message(STATUS "  Integration: ${BUILD_INTEGRATION}")
message(STATUS "  Tools: ${BUILD_TOOLS}")
message(STATUS "  Tests: ${BUILD_TESTS}")
if(BUILD_KERNEL_MODULES)
    message(STATUS "  Kernel version: ${KERNEL_RELEASE}")
endif()
message(STATUS "")