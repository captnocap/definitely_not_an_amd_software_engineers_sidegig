# Product Overview

This project develops fully functional ROCm (Radeon Open Compute) drivers for consumer RDNA3 GPUs, enabling complete PyTorch compatibility and comprehensive ML/TTS model support.

## Core Mission
Enable consumer RDNA3 graphics cards (RX 7000 series) to function as first-class compute devices for AI/ML workloads, providing an alternative to NVIDIA's CUDA ecosystem.

## Target Hardware
- Consumer RDNA3 GPUs: RX 7900 XTX, 7900 XT, 7800 XT, 7700 XT, 7600
- Focus on unlocking compute capabilities that are artificially limited in consumer cards

## Key Capabilities
- **PyTorch Integration**: Full tensor operations, autograd support, and model training/inference
- **TTS Model Support**: Optimized kernels for Tacotron2, WaveGlow, FastSpeech2
- **ML Framework Compatibility**: Support for transformer models, computer vision, and reinforcement learning
- **Production Stability**: 24+ hour continuous operation with proper error handling and recovery
- **Performance Optimization**: Maximize compute unit utilization and memory bandwidth

## Success Metrics
- 5x+ performance improvement over CPU execution for TTS inference
- Seamless PyTorch GPU detection and utilization
- Stable long-running ML workloads without crashes or memory leaks
- Easy installation process with minimal technical knowledge required