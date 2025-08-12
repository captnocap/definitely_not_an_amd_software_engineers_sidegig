# Technology Stack

## Core Technologies
- **Language**: C for kernel drivers, C++ for userspace libraries, Python for testing/integration
- **Build System**: CMake with kernel module compilation support
- **Target Platform**: Linux (Ubuntu, Fedora, Arch, openSUSE)
- **Architecture**: x86_64 with cross-compilation support

## Key Components
- **Kernel Layer**: Extended AMDGPU kernel driver with compute queue management
- **Runtime Layer**: ROCm runtime API extensions for RDNA3 hardware
- **Library Layer**: Optimized ROCBlas, MIOpen, ROCfft implementations
- **Integration Layer**: PyTorch device backend and tensor operations

## Dependencies
- **ROCm Stack**: Existing ROCm compiler infrastructure and base libraries
- **AMDGPU Driver**: Base graphics driver for hardware access
- **DKMS**: Dynamic kernel module support for automatic rebuilding
- **PyTorch**: Framework integration and compatibility layer

## Hardware Interface
- **PCI Device IDs**: RX 7900 XTX, 7900 XT, 7800 XT, 7700 XT, 7600
- **Memory Management**: VRAM, GTT, system memory with optimized transfers
- **Compute Units**: Wavefront-level parallelism with SIMD optimization
- **Power/Thermal**: Integration with existing AMDGPU power management

## Common Commands

### Build System
```bash
# Clean build
make clean && make all

# Install drivers
make install

# Build with debug symbols
make DEBUG=1

# Cross-compile for different architecture
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
```

### Testing
```bash
# Run unit tests
make test-unit

# Run integration tests with PyTorch
make test-integration
python test_pytorch_integration.py

# Run performance benchmarks
python benchmark_suite.py

# Run stability tests (long-running)
make test-stability
```

### Development
```bash
# Generate code coverage
gcov -r .
lcov --capture --directory . --output-file coverage.info

# Load kernel module for testing
sudo insmod amdgpu-compute.ko

# Monitor GPU state during development
sudo cat /sys/kernel/debug/dri/0/amdgpu_gpu_recover
```

### Installation
```bash
# Install via package manager (when available)
sudo apt install rocm-rdna3-drivers

# Manual installation
sudo ./install.sh

# DKMS installation for automatic rebuilds
sudo dkms add . && sudo dkms build && sudo dkms install
```