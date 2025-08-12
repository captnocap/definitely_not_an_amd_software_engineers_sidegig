#ifndef RDNA3_DEVICE_IDS_H
#define RDNA3_DEVICE_IDS_H

#include <linux/pci.h>

/* RDNA3 Consumer GPU Device IDs */
#define PCI_DEVICE_ID_AMD_RDNA3_7900XTX    0x744C  /* Navi 31 XTX */
#define PCI_DEVICE_ID_AMD_RDNA3_7900XT     0x7448  /* Navi 31 XT */
#define PCI_DEVICE_ID_AMD_RDNA3_7800XT     0x7434  /* Navi 32 XT */
#define PCI_DEVICE_ID_AMD_RDNA3_7700XT     0x7424  /* Navi 32 XL */
#define PCI_DEVICE_ID_AMD_RDNA3_7600       0x7414  /* Navi 33 XL */

/* Additional RDNA3 variants that might exist */
#define PCI_DEVICE_ID_AMD_RDNA3_7900GRE    0x744A  /* Navi 31 GRE (if it exists) */
#define PCI_DEVICE_ID_AMD_RDNA3_7800       0x7430  /* Navi 32 (non-XT variant) */
#define PCI_DEVICE_ID_AMD_RDNA3_7600S      0x7410  /* Navi 33 S variant */

/* PCI Vendor ID for AMD */
#define PCI_VENDOR_ID_AMD                  0x1002

/* RDNA3 Device Information Structure */
struct rdna3_device_spec {
    uint16_t device_id;
    uint16_t revision_mask;  /* Which revisions are supported */
    const char *marketing_name;
    const char *codename;
    
    /* Hardware specifications */
    uint32_t compute_units;
    uint32_t shader_engines;
    uint32_t shader_arrays_per_se;
    uint32_t cu_per_shader_array;
    uint32_t simd_per_cu;
    uint32_t wavefront_size;
    
    /* Memory specifications */
    uint32_t memory_bus_width;
    uint32_t memory_type;  /* GDDR6 = 6 */
    uint64_t max_memory_size;
    
    /* Clock specifications (in MHz) */
    uint32_t base_clock;
    uint32_t boost_clock;
    uint32_t memory_clock;
    
    /* Compute capabilities */
    uint32_t max_workgroup_size;
    uint32_t max_workgroups_per_cu;
    uint32_t lds_size_per_cu;  /* Local Data Share size in KB */
    
    /* Cache hierarchy */
    uint32_t l1_cache_size_per_cu;  /* in KB */
    uint32_t l2_cache_size;         /* in KB */
    uint32_t l3_cache_size;         /* in KB, if present */
};

/* RDNA3 Device Specifications Database */
static const struct rdna3_device_spec rdna3_device_specs[] = {
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7900XTX,
        .revision_mask = 0xFF,  /* All revisions supported */
        .marketing_name = "Radeon RX 7900 XTX",
        .codename = "Navi 31 XTX",
        .compute_units = 96,
        .shader_engines = 6,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 8,
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 384,
        .memory_type = 6,  /* GDDR6 */
        .max_memory_size = 24ULL * 1024 * 1024 * 1024,  /* 24GB */
        .base_clock = 1855,
        .boost_clock = 2500,
        .memory_clock = 2500,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 6144,  /* 6MB */
        .l3_cache_size = 96 * 1024,  /* 96MB Infinity Cache */
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7900XT,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7900 XT",
        .codename = "Navi 31 XT",
        .compute_units = 84,
        .shader_engines = 6,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 7,  /* Some disabled */
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 320,
        .memory_type = 6,
        .max_memory_size = 20ULL * 1024 * 1024 * 1024,  /* 20GB */
        .base_clock = 1500,
        .boost_clock = 2400,
        .memory_clock = 2500,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 5120,  /* 5MB */
        .l3_cache_size = 80 * 1024,  /* 80MB Infinity Cache */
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
        .max_memory_size = 16ULL * 1024 * 1024 * 1024,  /* 16GB */
        .base_clock = 1295,
        .boost_clock = 2430,
        .memory_clock = 2438,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 4096,  /* 4MB */
        .l3_cache_size = 64 * 1024,  /* 64MB Infinity Cache */
    },
    {
        .device_id = PCI_DEVICE_ID_AMD_RDNA3_7700XT,
        .revision_mask = 0xFF,
        .marketing_name = "Radeon RX 7700 XT",
        .codename = "Navi 32 XL",
        .compute_units = 54,
        .shader_engines = 4,
        .shader_arrays_per_se = 2,
        .cu_per_shader_array = 7,  /* Some disabled */
        .simd_per_cu = 4,
        .wavefront_size = 32,
        .memory_bus_width = 192,
        .memory_type = 6,
        .max_memory_size = 12ULL * 1024 * 1024 * 1024,  /* 12GB */
        .base_clock = 1700,
        .boost_clock = 2544,
        .memory_clock = 2250,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 3072,  /* 3MB */
        .l3_cache_size = 48 * 1024,  /* 48MB Infinity Cache */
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
        .max_memory_size = 8ULL * 1024 * 1024 * 1024,  /* 8GB */
        .base_clock = 1720,
        .boost_clock = 2655,
        .memory_clock = 2250,
        .max_workgroup_size = 1024,
        .max_workgroups_per_cu = 40,
        .lds_size_per_cu = 128,
        .l1_cache_size_per_cu = 32,
        .l2_cache_size = 2048,  /* 2MB */
        .l3_cache_size = 32 * 1024,  /* 32MB Infinity Cache */
    },
};

/* PCI Device ID table for driver matching */
static const struct pci_device_id rdna3_pci_ids[] = {
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7900XTX) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7900XT) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7800XT) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7700XT) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7600) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7900GRE) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7800) },
    { PCI_DEVICE(PCI_VENDOR_ID_AMD, PCI_DEVICE_ID_AMD_RDNA3_7600S) },
    { 0, }  /* Terminate list */
};

MODULE_DEVICE_TABLE(pci, rdna3_pci_ids);

/* Helper functions */
const struct rdna3_device_spec *rdna3_get_device_spec(uint16_t device_id);
const char *rdna3_get_device_name(uint16_t device_id);
bool rdna3_is_supported_device(uint16_t vendor_id, uint16_t device_id);

#endif /* RDNA3_DEVICE_IDS_H */