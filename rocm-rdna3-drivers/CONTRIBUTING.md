# Contributing to ROCm RDNA3 Drivers

Thanks for your interest in contributing to this "definitely not an AMD engineer's side project"!

## Code of Conduct

1. Don't brick anyone's GPU
2. Test on virtual machines or spare hardware first
3. When in doubt, add more safety checks
4. Remember: this started as an elaborate shitpost about AMD's consumer compute limitations

## Development Setup

### Prerequisites

- Linux development environment (Ubuntu 20.04+ recommended)
- Kernel headers for your running kernel
- CMake 3.16+
- GCC/Clang with C11 and C++17 support
- ROCm SDK (optional, for integration testing)
- A sense of humor about corporate GPU limitations

### Building

```bash
git clone https://github.com/definitely-not-amd/rocm-rdna3-drivers.git
cd rocm-rdna3-drivers
./scripts/build/build-all.sh debug
```

### Testing

**IMPORTANT: Do not test kernel modules on your primary system!**

Use VMs, containers, or dedicated test hardware:

```bash
# Unit tests (safe)
make test

# Integration tests (still safe)
python tests/integration/test_pytorch_integration.py

# Kernel module tests (USE CAUTION)
# Only run these on expendable hardware!
```

## Contribution Guidelines

### What We're Looking For

- **Kernel driver improvements**: Better hardware detection, memory management, queue handling
- **Library optimizations**: RDNA3-specific BLAS, convolution, FFT kernels
- **Framework integration**: PyTorch, TensorFlow compatibility layers
- **Testing infrastructure**: More comprehensive test coverage
- **Documentation**: Installation guides, troubleshooting, performance tuning
- **Safety improvements**: Better error handling, recovery mechanisms

### What We're NOT Looking For

- Code that could damage hardware
- Proprietary AMD code (we're clean-room implementing this)
- Anything that violates AMD's IP (stick to public documentation)
- Malicious code or backdoors
- Code without proper safety checks

### Pull Request Process

1. **Fork the repository**
2. **Create a feature branch**: `git checkout -b feature/amazing-optimization`
3. **Add comprehensive tests** for your changes
4. **Update documentation** as needed
5. **Ensure all safety checks pass**
6. **Submit a pull request** with detailed description

### Code Style

- Follow Linux kernel coding style for kernel modules
- Use consistent naming: `rdna3_*` for public APIs
- Add comprehensive error handling
- Include safety checks and validation
- Comment complex algorithms and hardware interactions

### Testing Requirements

- All new code must have unit tests
- Integration tests for framework compatibility
- Performance benchmarks for optimizations
- Safety tests for error conditions
- **Never test kernel modules on production systems**

## Architecture Overview

```
kernel/          # Kernel-space drivers (DANGEROUS ZONE)
├── amdgpu-compute/  # AMDGPU driver extensions
├── rdna3-hal/       # Hardware abstraction layer
└── memory-mgmt/     # GPU memory management

runtime/         # User-space runtime (safer)
├── device/          # Device discovery and management
├── context/         # Execution contexts
└── queue/           # Compute queue management

libraries/       # Optimized compute libraries (safest)
├── rocblas/         # Linear algebra
├── miopen/          # Deep learning primitives
└── rocfft/          # Fast Fourier transforms
```

## Safety Guidelines

### For Kernel Module Development

1. **Always develop in VMs first**
2. **Use QEMU with GPU passthrough for testing**
3. **Have recovery procedures ready**
4. **Test on expendable hardware only**
5. **Never commit untested kernel code**

### For Library Development

1. **Validate all inputs thoroughly**
2. **Add bounds checking everywhere**
3. **Test with known-good reference implementations**
4. **Profile for performance regressions**

### For Integration Development

1. **Mock hardware interfaces during development**
2. **Test with CPU-only fallbacks**
3. **Validate against existing ROCm behavior**
4. **Ensure graceful degradation**

## Getting Help

- **Issues**: Use GitHub issues for bugs and feature requests
- **Discussions**: Use GitHub discussions for questions and ideas
- **Discord**: [Link to community Discord] (when we set one up)
- **Documentation**: Check the `docs/` directory

## Legal Stuff

- This project is MIT licensed
- We're clean-room implementing based on public documentation
- Don't contribute any proprietary AMD code
- By contributing, you agree your code can be used under MIT license

## Recognition

Contributors will be listed in:
- `CONTRIBUTORS.md` file
- Release notes for significant contributions
- The eternal gratitude of RDNA3 owners everywhere

## Final Notes

Remember: this project exists because AMD decided consumer GPUs shouldn't do compute properly. We're fixing that through spite-driven engineering and community effort.

Let's show them how it should be done! 🚀

---

*"If you want something done right, reverse-engineer it yourself."*
- Definitely Not An AMD Engineer, 2025