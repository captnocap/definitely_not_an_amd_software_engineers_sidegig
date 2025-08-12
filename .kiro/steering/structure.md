# Project Structure

## Repository Organization

The project follows a layered architecture with clear separation between kernel-space drivers, userspace libraries, and integration layers.

```
rocm-rdna3-drivers/
├── kernel/                     # Kernel-space drivers and modules
│   ├── amdgpu-compute/        # Extended AMDGPU driver for compute
│   ├── rdna3-hal/             # Hardware Abstraction Layer
│   └── memory-mgmt/           # GPU memory management
├── runtime/                   # ROCm runtime extensions
│   ├── device/                # Device discovery and management
│   ├── context/               # Execution context handling
│   └── queue/                 # Compute queue management
├── libraries/                 # Optimized compute libraries
│   ├── rocblas/               # Linear algebra operations
│   ├── miopen/                # Deep learning primitives
│   └── rocfft/                # Fast Fourier transforms
├── integration/               # Framework integration layers
│   ├── pytorch/               # PyTorch device backend
│   ├── tensorflow/            # TensorFlow ROCm support
│   └── compatibility/         # CUDA compatibility layer
├── tools/                     # Development and debugging tools
│   ├── profiler/              # GPU kernel profiling
│   ├── debugger/              # GPU debugging interface
│   └── diagnostics/           # System diagnostic tools
├── tests/                     # Comprehensive test suites
│   ├── unit/                  # Component unit tests
│   ├── integration/           # Framework integration tests
│   ├── performance/           # Benchmarks and performance tests
│   └── stability/             # Long-running stability tests
├── scripts/                   # Build and installation scripts
│   ├── build/                 # CMake build configurations
│   ├── install/               # Distribution-specific installers
│   └── packaging/             # Package creation scripts
└── docs/                      # Documentation and guides
    ├── api/                   # API documentation
    ├── user/                  # User guides and tutorials
    └── developer/             # Developer documentation
```

## Key Architectural Principles

### Layered Design
- **Hardware Layer**: Direct hardware access through kernel drivers
- **Runtime Layer**: High-level compute API and resource management
- **Library Layer**: Optimized implementations of common operations
- **Integration Layer**: Framework-specific bindings and compatibility

### Modular Components
- Each major component is self-contained with clear interfaces
- Kernel modules can be loaded/unloaded independently for testing
- Libraries can be updated without affecting kernel drivers
- Integration layers are framework-specific and optional

### Error Handling Strategy
- Kernel-space: Graceful degradation with automatic recovery
- Runtime-space: Detailed error reporting with diagnostic information
- Application-space: Framework-native error handling integration

## File Naming Conventions

### Kernel Modules
- `rdna3_*.c` - RDNA3-specific hardware implementations
- `amdgpu_compute_*.c` - AMDGPU driver extensions
- `*_queue.c` - Queue management implementations
- `*_memory.c` - Memory management functions

### Libraries
- `rocblas_rdna3_*.cpp` - RDNA3-optimized BLAS operations
- `miopen_rdna3_*.cpp` - Deep learning primitive implementations
- `*_kernel.cpp` - GPU kernel implementations
- `*_host.cpp` - Host-side API implementations

### Integration
- `pytorch_*.cpp` - PyTorch-specific integration code
- `hip_*.cpp` - HIP API compatibility implementations
- `cuda_compat_*.cpp` - CUDA compatibility layer

### Testing
- `test_*.c` - Unit test implementations
- `bench_*.py` - Performance benchmark scripts
- `integration_*.py` - Integration test suites
- `stress_*.py` - Stability and stress tests