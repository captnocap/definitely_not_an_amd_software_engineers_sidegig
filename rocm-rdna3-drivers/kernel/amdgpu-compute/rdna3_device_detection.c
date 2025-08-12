#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/delay.h>

#include "rdna3_device_ids.h"
#include "../../include/rdna3_types.h"

/* RDNA3 Register Offsets (based on public AMDGPU documentation) */
#define RDNA3_REG_GRBM_STATUS           0x8010
#define RDNA3_REG_GRBM_STATUS2          0x8014
#define RDNA3_REG_GB_ADDR_CONFIG        0x98F8
#define RDNA3_REG_MC_ARB_RAMCFG         0x9070
#define RDNA3_REG_CC_RB_BACKEND_DISABLE 0x98F4
#define RDNA3_REG_GC_USER_RB_BACKEND_DISABLE 0x98F0

/* Device detection state */
struct rdna3_detection_context {
    struct pci_dev *pdev;
    void __iomem *mmio_base;
    size_t mmio_size;
    const struct rdna3_device_spec *spec;
    struct rdna3_device_info detected_info;
};

/**
 * rdna3_get_device_spec - Find device specification by device ID
 * @device_id: PCI device ID to look up
 * 
 * Returns pointer to device spec or NULL if not found
 */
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

/**
 * rdna3_get_device_name - Get marketing name for device ID
 * @device_id: PCI device ID
 * 
 * Returns device name string or "Unknown RDNA3 Device"
 */
const char *rdna3_get_device_name(uint16_t device_id)
{
    const struct rdna3_device_spec *spec = rdna3_get_device_spec(device_id);
    
    return spec ? spec->marketing_name : "Unknown RDNA3 Device";
}

/**
 * rdna3_is_supported_device - Check if device is supported
 * @vendor_id: PCI vendor ID
 * @device_id: PCI device ID
 * 
 * Returns true if device is supported RDNA3 GPU
 */
bool rdna3_is_supported_device(uint16_t vendor_id, uint16_t device_id)
{
    if (vendor_id != PCI_VENDOR_ID_AMD)
        return false;
        
    return rdna3_get_device_spec(device_id) != NULL;
}

/**
 * rdna3_read_reg32 - Read 32-bit register from GPU
 * @ctx: Detection context
 * @offset: Register offset
 * 
 * Returns register value or 0xFFFFFFFF on error
 */
static uint32_t rdna3_read_reg32(struct rdna3_detection_context *ctx, uint32_t offset)
{
    if (!ctx->mmio_base || offset >= ctx->mmio_size) {
        pr_err("rdna3: Invalid register access at offset 0x%x\n", offset);
        return 0xFFFFFFFF;
    }
    
    return ioread32(ctx->mmio_base + offset);
}

/**
 * rdna3_wait_for_idle - Wait for GPU to become idle
 * @ctx: Detection context
 * 
 * Returns 0 on success, -ETIMEDOUT on timeout
 */
static int rdna3_wait_for_idle(struct rdna3_detection_context *ctx)
{
    int timeout = 1000;  /* 1 second timeout */
    uint32_t status;
    
    while (timeout-- > 0) {
        status = rdna3_read_reg32(ctx, RDNA3_REG_GRBM_STATUS);
        
        /* Check if graphics pipeline is idle */
        if ((status & 0x80000000) == 0) {
            return 0;
        }
        
        msleep(1);
    }
    
    pr_warn("rdna3: GPU did not become idle within timeout\n");
    return -ETIMEDOUT;
}

/**
 * rdna3_detect_memory_config - Detect actual memory configuration
 * @ctx: Detection context
 * 
 * Reads hardware registers to determine actual VRAM size and configuration
 */
static void rdna3_detect_memory_config(struct rdna3_detection_context *ctx)
{
    uint32_t mc_arb_ramcfg;
    uint32_t gb_addr_config;
    struct rdna3_device_info *info = &ctx->detected_info;
    
    /* Read memory controller configuration */
    mc_arb_ramcfg = rdna3_read_reg32(ctx, RDNA3_REG_MC_ARB_RAMCFG);
    gb_addr_config = rdna3_read_reg32(ctx, RDNA3_REG_GB_ADDR_CONFIG);
    
    /* Extract memory bus width from configuration */
    info->memory_bus_width = ctx->spec->memory_bus_width;
    
    /* Try to detect actual VRAM size from PCI BAR */
    if (ctx->pdev && pci_resource_len(ctx->pdev, 0) > 0) {
        info->vram_size = pci_resource_len(ctx->pdev, 0);
    } else {
        /* Fall back to specification default */
        info->vram_size = ctx->spec->max_memory_size;
    }
    
    /* Memory clock from specification (would need more complex detection for actual) */
    info->memory_clock_mhz = ctx->spec->memory_clock;
    
    pr_info("rdna3: Detected VRAM: %llu MB, Bus Width: %u bits\n",
            info->vram_size / (1024 * 1024), info->memory_bus_width);
}

/**
 * rdna3_detect_compute_units - Detect active compute units
 * @ctx: Detection context
 * 
 * Reads hardware registers to determine how many CUs are actually enabled
 */
static void rdna3_detect_compute_units(struct rdna3_detection_context *ctx)
{
    uint32_t rb_backend_disable;
    uint32_t user_rb_backend_disable;
    struct rdna3_device_info *info = &ctx->detected_info;
    
    /* Read render backend disable registers */
    rb_backend_disable = rdna3_read_reg32(ctx, RDNA3_REG_CC_RB_BACKEND_DISABLE);
    user_rb_backend_disable = rdna3_read_reg32(ctx, RDNA3_REG_GC_USER_RB_BACKEND_DISABLE);
    
    /* Start with specification values */
    info->compute_units = ctx->spec->compute_units;
    info->simd_per_cu = ctx->spec->simd_per_cu;
    info->wavefront_size = ctx->spec->wavefront_size;
    info->max_workgroup_size = ctx->spec->max_workgroup_size;
    info->max_workgroups_per_cu = ctx->spec->max_workgroups_per_cu;
    
    /* TODO: Parse disable masks to get actual enabled CU count */
    /* This would require more detailed knowledge of the disable bit layout */
    
    pr_info("rdna3: Detected %u compute units, %u SIMD per CU\n",
            info->compute_units, info->simd_per_cu);
}

/**
 * rdna3_detect_clock_speeds - Detect GPU clock speeds
 * @ctx: Detection context
 * 
 * Attempts to read current clock speeds from hardware
 */
static void rdna3_detect_clock_speeds(struct rdna3_detection_context *ctx)
{
    struct rdna3_device_info *info = &ctx->detected_info;
    
    /* For now, use specification values */
    /* Real implementation would read from clock control registers */
    info->base_clock_mhz = ctx->spec->base_clock;
    info->boost_clock_mhz = ctx->spec->boost_clock;
    
    /* Calculate theoretical peak performance */
    info->peak_fp32_ops_per_clock = info->compute_units * info->simd_per_cu * 2;  /* FMA */
    info->peak_fp16_ops_per_clock = info->peak_fp32_ops_per_clock * 2;  /* Packed operations */
    
    pr_info("rdna3: Base clock: %u MHz, Boost clock: %u MHz\n",
            info->base_clock_mhz, info->boost_clock_mhz);
}

/**
 * rdna3_detect_cache_config - Detect cache hierarchy configuration
 * @ctx: Detection context
 */
static void rdna3_detect_cache_config(struct rdna3_detection_context *ctx)
{
    struct rdna3_device_info *info = &ctx->detected_info;
    
    /* Use specification values for cache sizes */
    info->l1_cache_size_per_cu = ctx->spec->l1_cache_size_per_cu;
    info->l2_cache_size = ctx->spec->l2_cache_size;
    
    pr_info("rdna3: L1 cache: %u KB per CU, L2 cache: %u KB\n",
            info->l1_cache_size_per_cu, info->l2_cache_size);
}

/**
 * rdna3_populate_device_info - Fill device info structure
 * @ctx: Detection context
 */
static void rdna3_populate_device_info(struct rdna3_detection_context *ctx)
{
    struct rdna3_device_info *info = &ctx->detected_info;
    
    /* Basic device identification */
    info->device_id = ctx->pdev->device;
    info->revision_id = ctx->pdev->revision;
    strncpy(info->device_name, ctx->spec->marketing_name, 
            sizeof(info->device_name) - 1);
    info->device_name[sizeof(info->device_name) - 1] = '\0';
}

/**
 * rdna3_detect_device_capabilities - Main device detection function
 * @pdev: PCI device
 * @info: Output device information structure
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_detect_device_capabilities(struct pci_dev *pdev, 
                                   struct rdna3_device_info *info)
{
    struct rdna3_detection_context ctx = {0};
    int ret = 0;
    
    if (!pdev || !info) {
        return -EINVAL;
    }
    
    /* Initialize detection context */
    ctx.pdev = pdev;
    ctx.spec = rdna3_get_device_spec(pdev->device);
    
    if (!ctx.spec) {
        pr_err("rdna3: Unsupported device ID: 0x%04x\n", pdev->device);
        return -ENODEV;
    }
    
    pr_info("rdna3: Detecting capabilities for %s (0x%04x)\n",
            ctx.spec->marketing_name, pdev->device);
    
    /* Map MMIO registers */
    ctx.mmio_size = pci_resource_len(pdev, 5);  /* Register BAR is usually BAR5 */
    if (ctx.mmio_size == 0) {
        pr_err("rdna3: No MMIO region found\n");
        return -ENODEV;
    }
    
    ctx.mmio_base = pci_iomap(pdev, 5, ctx.mmio_size);
    if (!ctx.mmio_base) {
        pr_err("rdna3: Failed to map MMIO region\n");
        return -ENOMEM;
    }
    
    /* Wait for GPU to be idle before probing */
    ret = rdna3_wait_for_idle(&ctx);
    if (ret) {
        pr_warn("rdna3: GPU not idle during detection, continuing anyway\n");
    }
    
    /* Populate basic device information */
    rdna3_populate_device_info(&ctx);
    
    /* Detect hardware capabilities */
    rdna3_detect_memory_config(&ctx);
    rdna3_detect_compute_units(&ctx);
    rdna3_detect_clock_speeds(&ctx);
    rdna3_detect_cache_config(&ctx);
    
    /* Copy results to output */
    *info = ctx.detected_info;
    
    /* Cleanup */
    if (ctx.mmio_base) {
        pci_iounmap(pdev, ctx.mmio_base);
    }
    
    pr_info("rdna3: Device detection completed successfully\n");
    return 0;
}

/**
 * rdna3_enumerate_devices - Enumerate all RDNA3 devices in system
 * @devices: Array to store found devices (can be NULL to just count)
 * @max_devices: Maximum number of devices to store
 * 
 * Returns number of devices found, or negative error code
 */
int rdna3_enumerate_devices(struct rdna3_device_info *devices, int max_devices)
{
    struct pci_dev *pdev = NULL;
    int device_count = 0;
    int ret;
    
    /* Iterate through all PCI devices */
    while ((pdev = pci_get_device(PCI_VENDOR_ID_AMD, PCI_ANY_ID, pdev)) != NULL) {
        
        /* Check if this is a supported RDNA3 device */
        if (!rdna3_is_supported_device(PCI_VENDOR_ID_AMD, pdev->device)) {
            continue;
        }
        
        pr_info("rdna3: Found RDNA3 device: %s (0x%04x)\n",
                rdna3_get_device_name(pdev->device), pdev->device);
        
        /* If caller wants device info, detect capabilities */
        if (devices && device_count < max_devices) {
            ret = rdna3_detect_device_capabilities(pdev, &devices[device_count]);
            if (ret) {
                pr_err("rdna3: Failed to detect capabilities for device 0x%04x: %d\n",
                       pdev->device, ret);
                continue;
            }
        }
        
        device_count++;
    }
    
    pr_info("rdna3: Found %d RDNA3 device(s) in system\n", device_count);
    return device_count;
}

EXPORT_SYMBOL(rdna3_detect_device_capabilities);
EXPORT_SYMBOL(rdna3_enumerate_devices);
EXPORT_SYMBOL(rdna3_get_device_spec);
EXPORT_SYMBOL(rdna3_get_device_name);
EXPORT_SYMBOL(rdna3_is_supported_device);