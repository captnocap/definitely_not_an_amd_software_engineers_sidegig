# ROCm RDNA3 Drivers

**Definitely Not An AMD Software Engineer's Side Gig™**

A comprehensive ROCm driver implementation for consumer RDNA3 GPUs, because apparently AMD thinks your 7900 XTX shouldn't be allowed to do compute.

## What This Is

This project implements fully functional ROCm drivers for consumer RDNA3 GPUs (RX 7000 series), enabling:
- Complete PyTorch compatibility with GPU acceleration
- TTS model support (Tacotron2, WaveGlow, FastSpeech2)
- Full ML framework integration (PyTorch, TensorFlow)
- Production-grade stability and performance optimization

## What This Isn't

- An official AMD product (obviously)
- A guarantee that your GPU won't become an expensive paperweight
- Legal advice on warranty voiding

## Supported Hardware

- RX 7900 XTX
- RX 7900 XT  
- RX 7800 XT
- RX 7700 XT
- RX 7600

## Project Status

🚧 **UNDER ACTIVE DEVELOPMENT** 🚧

This is a work in progress. Do not run on production systems or GPUs you care about.

## Architecture

```
rocm-rdna3-drivers/
├── kernel/          # Kernel-space drivers and modules
├── runtime/         # ROCm runtime extensions  
├── libraries/       # Optimized compute libraries
├── integration/     # Framework integration layers
├── tools/           # Development and debugging tools
├── tests/           # Comprehensive test suites
├── scripts/         # Build and installation scripts
└── docs/            # Documentation and guides
```

## Building

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## Installation

**WARNING: This will modify kernel modules. Use at your own risk.**

```bash
sudo make install
```

## Contributing

PRs welcome, especially if you're an AMD engineer who's tired of artificial compute limitations.

## License

MIT License - Because open source is how we fix corporate nonsense.

## Disclaimer

This project is not affiliated with AMD. Use at your own risk. May void warranties, cause spontaneous GPU combustion, or result in AMD finally releasing proper consumer compute drivers out of spite.