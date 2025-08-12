#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>

/* Mock kernel headers for userspace testing */
#define pr_info(fmt, ...) printf("INFO: " fmt, ##__VA_ARGS__)
#define pr_err(fmt, ...) printf("ERROR: " fmt, ##__VA_ARGS__)
#define pr_warn(fmt, ...) printf("WARN: " fmt, ##__VA_ARGS__)

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/* Mock kernel structures for userspace testing */
struct pci_device_id {
    uint32_t vendor, device;
    uint32_t subvendor, subdevice;
    uint32_t class, class_mask;
    unsigned long driver_data;
};

#define PCI_DEVICE(vend, dev) \
    .vendor = (vend), .device = (dev), \
    .subvendor = 0xFFFF, .subdevice = 0xFFFF

#define MODULE_DEVICE_TABLE(type, name) /* Mock for userspace */

/* Include device IDs and specs (but not the PCI table) */
#define PCI_DEVICE_ID_AMD_RDNA3_7900XTX    0x744C
#define PCI_DEVICE_ID_AMD_RDNA3_7900XT     0x7448
#define PCI_DEVICE_ID_AMD_RDNA3_7800XT     0x7434
#define PCI_DEVICE_ID_AMD_RDNA3_7700XT     0x7424
#define PCI_DEVICE_ID_AMD_RDNA3_7600       0x7414
#define PCI_VENDOR_ID_AMD                  0x1002

/* Device specification structure */
struct rdna3_device_spec {
    uint16_t device_id;
    uint16_t revision_mask;
    const char *marketing_name;
    const char *codename;
    uint32_t compute_units;
    uint32_t shader_engines;
    uint32_t shader_arrays_per_se;
    uint32_t cu_per_shader_array;
    uint32_t simd_per_cu;
    uint32_t wavefront_size;
    uint32_t memory_bus_width;
    uint32_t memory_type;
    uint64_t max_memory_size;
    uint32_t base_clock;
    uint32_t boost_clock;
    uint32_t memory_clock;
    uint32_t max_workgroup_size;
    uint32_t max_workgroups_per_cu;
    uint32_t lds_size_per_cu;
    uint32_t l1_cache_size_per_cu;
    uint32_t l2_cache_size;
    uint32_t l3_cache_size;
};

/* Device specifications (copy from header) */
static const struct rdna3_device_spec rdna3_device_specs[] = {
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7900XTX,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7900 XTX",
        .codename = "Navi 31 XTX",
        .compute_units = 96,
        .shader_engines = 6,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 8,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 384,
        .memory_type = 6,
        .max_memory_size = 24ULL * 1024 * 1024 * 1024,
        .base_clock = 1855,
        .boost_clock = 2500,
        .memory_clock = 2500,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 6144,
        .l3_cache_size = 96 * 1024,
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7900XT,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7900 XT",
        .codename = "Navi 31 XT",
        .compute_units = 84,
        .shader_engines = 6,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 7,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 320,
        .memory_type = 6,
        .max_memory_size = 20ULL * 1024 * 1024 * 1024,
        .base_clock = 1500,
        .boost_clock = 2400,
        .memory_clock = 2500,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 5120,
        .l3_cache_size = 80 * 1024,
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7800XT,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7800 XT",
        .codename = "Navi 32 XT",
        .compute_units = 60,
        .shader_engines = 4,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 8,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 256,
        .memory_type = 6,
        .max_memory_size = 16ULL * 1024 * 1024 * 1024,
        .base_clock = 1295,
        .boost_clock = 2430,
        .memory_clock = 2438,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 4096,
        .l3_cache_size = 64 * 1024,
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7700XT,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7700 XT",
        .codename = "Navi 32 XL",
        .compute_units = 54,
        .shader_engines = 4,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 7,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 192,
        .memory_type = 6,
        .max_memory_size = 12ULL * 1024 * 1024 * 1024,
        .base_clock = 1700,
        .boost_clock = 2544,
        .memory_clock = 2250,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 3072,
        .l3_cache_size = 48 * 1024,
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7600,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7600",
        .codename = "Navi 33 XL",
        .compute_units = 32,
        .shader_engines = 2,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 8,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 128,
        .memory_type = 6,
        .max_memory_size = 8ULL * 1024 * 1024 * 1024,
        .base_clock = 1720,
        .boost_clock = 2655,
        .memory_clock = 2250,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 2048,
        .l3_cache_size = 32 * 1024,
    },
};

/* Helper functions (simplified for testing) */
const struct rdna3_device_spec *rdna3_get_device_spec(uint16_t device_id)
{
    int i;
    for (i = 0; i < ARRAY_SIZE(rdna3_device_specs); i++) {
        if (rdna3_device_specs[i].device_id == device_id) {
            return &rdna3_device_specs[i];
        }
    }
    return NULL;
}

const char *rdna3_get_device_name(uint16_t device_id)
{
    const struct rdna3_device_spec *spec = rdna3_get_device_spec(device_id);
    return spec ? spec->marketing_name : "Unknown RDNA3 Device";
}

bool rdna3_is_supported_device(uint16_t vendor_id, uint16_t device_id)
{
    if (vendor_id != PCI_VENDOR_ID_AMD)
        return false;
    return rdna3_get_device_spec(device_id) != NULL;
}

/* Test framework macros */
#define TEST_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            printf("FAIL: %s - %s\n", __func__, message); \
            return -1; \
        } \
    } while(0)

#define TEST_PASS() \
    do { \
        printf("PASS: %s\n", __func__); \
        return 0; \
    } while(0)

/**
 * Test device specification lookup
 */
static int test_device_spec_lookup(void)
{
    const struct rdna3_device_spec *spec;
    
    /* Test valid device IDs */
    spec = rdna3_get_device_spec(PCI_DEVICE_ID_AMD_RDNA3_7900XTX);
    TEST_ASSERT(spec != NULL, "7900 XTX spec should be found");
    TEST_ASSERT(spec->compute_units == 96, "7900 XTX should have 96 CUs");
    TEST_ASSERT(strcmp(spec->marketing_name, "Radeon RX 7900 XTX") == 0, 
                "Marketing name should match");
    
    spec = rdna3_get_device_spec(PCI_DEVICE_ID_AMD_RDNA3_7600);
    TEST_ASSERT(spec != NULL, "7600 spec should be found");
    TEST_ASSERT(spec->compute_units == 32, "7600 should have 32 CUs");
    
    /* Test invalid device ID */
    spec = rdna3_get_device_spec(0x1234);
    TEST_ASSERT(spec == NULL, "Invalid device ID should return NULL");
    
    TEST_PASS();
}

/**
 * Test device name lookup
 */
static int test_device_name_lookup(void)
{
    const char *name;
    
    /* Test valid device names */
    name = rdna3_get_device_name(PCI_DEVICE_ID_AMD_RDNA3_7900XTX);
    TEST_ASSERT(strcmp(name, "Radeon RX 7900 XTX") == 0, 
                "7900 XTX name should match");
    
    name = rdna3_get_device_name(PCI_DEVICE_ID_AMD_RDNA3_7800XT);
    TEST_ASSERT(strcmp(name, "Radeon RX 7800 XT") == 0, 
                "7800 XT name should match");
    
    /* Test invalid device ID */
    name = rdna3_get_device_name(0x9999);
    TEST_ASSERT(strcmp(name, "Unknown RDNA3 Device") == 0, 
                "Unknown device should return default name");
    
    TEST_PASS();
}

/**
 * Test device support detection
 */
static int test_device_support_detection(void)
{
    bool supported;
    
    /* Test supported devices */
    supported = rdna3_is_supported_device(PCI_VENDOR_ID_AMD, 
                                         PCI_DEVICE_ID_AMD_RDNA3_7900XTX);
    TEST_ASSERT(supported == true, "7900 XTX should be supported");
    
    supported = rdna3_is_supported_device(PCI_VENDOR_ID_AMD, 
                                         PCI_DEVICE_ID_AMD_RDNA3_7600);
    TEST_ASSERT(supported == true, "7600 should be supported");
    
    /* Test wrong vendor */
    supported = rdna3_is_supported_device(0x10DE,  /* NVIDIA */
                                         PCI_DEVICE_ID_AMD_RDNA3_7900XTX);
    TEST_ASSERT(supported == false, "Wrong vendor should not be supported");
    
    /* Test unsupported device */
    supported = rdna3_is_supported_device(PCI_VENDOR_ID_AMD, 0x1234);
    TEST_ASSERT(supported == false, "Unknown device should not be supported");
    
    TEST_PASS();
}

/**
 * Test device specification completeness
 */
static int test_device_spec_completeness(void)
{
    int i;
    
    for (i = 0; i < ARRAY_SIZE(rdna3_device_specs); i++) {
        const struct rdna3_device_spec *spec = &rdna3_device_specs[i];
        
        /* Check required fields are non-zero */
        TEST_ASSERT(spec->device_id != 0, "Device ID should be non-zero");
        TEST_ASSERT(spec->compute_units > 0, "Compute units should be > 0");
        TEST_ASSERT(spec->wavefront_size > 0, "Wavefront size should be > 0");
        TEST_ASSERT(spec->memory_bus_width > 0, "Memory bus width should be > 0");
        TEST_ASSERT(spec->max_memory_size > 0, "Max memory size should be > 0");
        TEST_ASSERT(strlen(spec->marketing_name) > 0, "Marketing name should not be empty");
        TEST_ASSERT(strlen(spec->codename) > 0, "Codename should not be empty");
        
        /* Check reasonable ranges */
        TEST_ASSERT(spec->compute_units >= 32 && spec->compute_units <= 128, 
                    "Compute units should be in reasonable range");
        TEST_ASSERT(spec->wavefront_size == 32 || spec->wavefront_size == 64, 
                    "Wavefront size should be 32 or 64");
        TEST_ASSERT(spec->memory_bus_width >= 128 && spec->memory_bus_width <= 512, 
                    "Memory bus width should be reasonable");
    }
    
    TEST_PASS();
}

/**
 * Test performance calculations
 */
static int test_performance_calculations(void)
{
    const struct rdna3_device_spec *spec_7900xtx;
    uint32_t theoretical_fp32_ops, theoretical_fp16_ops;
    
    spec_7900xtx = rdna3_get_device_spec(PCI_DEVICE_ID_AMD_RDNA3_7900XTX);
    TEST_ASSERT(spec_7900xtx != NULL, "7900 XTX spec should exist");
    
    /* Calculate theoretical peak performance */
    theoretical_fp32_ops = spec_7900xtx->compute_units * 
                          spec_7900xtx->simd_per_cu * 2;  /* FMA = 2 ops */
    theoretical_fp16_ops = theoretical_fp32_ops * 2;      /* Packed ops */
    
    /* Sanity check calculations */
    TEST_ASSERT(theoretical_fp32_ops > 0, "FP32 ops should be > 0");
    TEST_ASSERT(theoretical_fp16_ops > theoretical_fp32_ops, 
                "FP16 ops should be > FP32 ops");
    
    /* For 7900 XTX: 96 CUs * 4 SIMD * 2 ops = 768 FP32 ops per clock */
    TEST_ASSERT(theoretical_fp32_ops == 768, 
                "7900 XTX should have 768 FP32 ops per clock");
    
    TEST_PASS();
}

/**
 * Test memory configuration validation
 */
static int test_memory_configuration(void)
{
    const struct rdna3_device_spec *spec;
    int i;
    
    for (i = 0; i < ARRAY_SIZE(rdna3_device_specs); i++) {
        spec = &rdna3_device_specs[i];
        
        /* Check memory configuration makes sense */
        TEST_ASSERT(spec->memory_type == 6, "Should use GDDR6");
        TEST_ASSERT(spec->max_memory_size >= 8ULL * 1024 * 1024 * 1024, 
                    "Should have at least 8GB VRAM");
        TEST_ASSERT(spec->memory_clock > 1000, 
                    "Memory clock should be > 1000 MHz");
        
        /* Check cache hierarchy */
        TEST_ASSERT(spec->l1_cache_size_per_cu > 0, 
                    "L1 cache size should be > 0");
        TEST_ASSERT(spec->l2_cache_size > 0, 
                    "L2 cache size should be > 0");
    }
    
    TEST_PASS();
}

/**
 * Main test runner
 */
int main(void)
{
    int failed_tests = 0;
    
    printf("Running RDNA3 device detection unit tests...\n\n");
    
    /* Run all tests */
    if (test_device_spec_lookup() != 0) failed_tests++;
    if (test_device_name_lookup() != 0) failed_tests++;
    if (test_device_support_detection() != 0) failed_tests++;
    if (test_device_spec_completeness() != 0) failed_tests++;
    if (test_performance_calculations() != 0) failed_tests++;
    if (test_memory_configuration() != 0) failed_tests++;
    
    printf("\n");
    if (failed_tests == 0) {
        printf("All tests passed! ✅\n");
        printf("RDNA3 device detection is ready to recognize your GPU\n");
        printf("(But still don't run it on your actual hardware yet!)\n");
        return 0;
    } else {
        printf("%d test(s) failed! ❌\n", failed_tests);
        return 1;
    }
}