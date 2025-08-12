# Development and debugging tools build configuration

# GPU profiler tool
add_executable(rdna3-profiler
    profiler/rdna3_profiler_main.c
    profiler/rdna3_kernel_profiler.c
    profiler/rdna3_memory_profiler.c
    profiler/rdna3_performance_analyzer.c
)

target_link_libraries(rdna3-profiler
    rocm-rdna3-runtime
    pthread
)

# GPU debugger interface
add_executable(rdna3-debugger
    debugger/rdna3_debugger_main.c
    debugger/rdna3_breakpoints.c
    debugger/rdna3_memory_inspector.c
    debugger/rdna3_state_dumper.c
)

target_link_libraries(rdna3-debugger
    rocm-rdna3-runtime
    pthread
)

# System diagnostic tool
add_executable(rdna3-diagnostics
    diagnostics/rdna3_diagnostics_main.c
    diagnostics/rdna3_hardware_check.c
    diagnostics/rdna3_driver_check.c
    diagnostics/rdna3_performance_check.c
)

target_link_libraries(rdna3-diagnostics
    rocm-rdna3-runtime
)

# Installation
install(TARGETS rdna3-profiler rdna3-debugger rdna3-diagnostics
    RUNTIME DESTINATION bin
)

# Install tool scripts
install(PROGRAMS
    scripts/rdna3-setup-check.sh
    scripts/rdna3-benchmark.sh
    scripts/rdna3-stress-test.sh
    DESTINATION bin
)

# Subdirectories
add_subdirectory(profiler)
add_subdirectory(debugger)
add_subdirectory(diagnostics)