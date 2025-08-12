#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/slab.h>

#include "rdna3_registers.h"
#include "../../include/rdna3_types.h"

/**
 * RDNA3 Hardware Abstraction Layer - Device Management
 * 
 * This is where we actually talk to the silicon and tell it:
 * "Yes, you ARE a compute device, regardless of what AMD marketing says"
 */

/* HAL device context */
struct rdna3_hal_device {
    struct pci_dev *pdev;
    void __iomem *mmio_base;
    size_t mmio_size;
    
    /* Hardware state */
    bool initialized;
    bool compute_enabled;
    uint32_t active_cu_mask;
    
    /* Performance monitoring */
    uint64_t register_reads;
    uint64_t register_writes;
    
    /* Error tracking */
    uint32_t last_error;
    uint32_t error_count;
};

/**
 * rdna3_hal_read_reg32 - Read 32-bit register with safety checks
 * @hal_dev: HAL device context
 * @offset: Register offset
 * 
 * Returns register value or 0xFFFFFFFF on error
 */
static uint32_t rdna3_hal_read_reg32(struct rdna3_hal_device *hal_dev, uint32_t offset)
{
    uint32_t value;
    
    if (!hal_dev || !hal_dev->mmio_base) {
        pr_err("rdna3_hal: Invalid device context for register read\n");
        return 0xFFFFFFFF;
    }
    
    if (!RDNA3_REG_VALID_RANGE(offset)) {
        pr_err("rdna3_hal: Invalid register offset 0x%x\n", offset);
        hal_dev->error_count++;
        return 0xFFFFFFFF;
    }
    
    if (offset >= hal_dev->mmio_size) {
        pr_err("rdna3_hal: Register offset 0x%x exceeds MMIO size\n", offset);
        hal_dev->error_count++;
        return 0xFFFFFFFF;
    }
    
    value = ioread32(hal_dev->mmio_base + offset);
    hal_dev->register_reads++;
    
    return value;
}

/**
 * rdna3_hal_write_reg32 - Write 32-bit register with safety checks
 * @hal_dev: HAL device context
 * @offset: Register offset
 * @value: Value to write
 */
static void rdna3_hal_write_reg32(struct rdna3_hal_device *hal_dev, 
                                 uint32_t offset, uint32_t value)
{
    if (!hal_dev || !hal_dev->mmio_base) {
        pr_err("rdna3_hal: Invalid device context for register write\n");
        return;
    }
    
    if (!RDNA3_REG_VALID_RANGE(offset)) {
        pr_err("rdna3_hal: Invalid register offset 0x%x\n", offset);
        hal_dev->error_count++;
        return;
    }
    
    if (offset >= hal_dev->mmio_size) {
        pr_err("rdna3_hal: Register offset 0x%x exceeds MMIO size\n", offset);
        hal_dev->error_count++;
        return;
    }
    
    iowrite32(value, hal_dev->mmio_base + offset);
    hal_dev->register_writes++;
}

/**
 * rdna3_hal_wait_for_idle - Wait for GPU to become idle
 * @hal_dev: HAL device context
 * @timeout_ms: Timeout in milliseconds
 * 
 * Returns 0 on success, -ETIMEDOUT on timeout
 */
static int rdna3_hal_wait_for_idle(struct rdna3_hal_device *hal_dev, int timeout_ms)
{
    uint32_t status;
    int timeout = timeout_ms;
    
    while (timeout-- > 0) {
        status = rdna3_hal_read_reg32(hal_dev, RDNA3_REG_GRBM_STATUS);
        
        /* Check if graphics pipeline is idle */
        if (!(status & RDNA3_GRBM_STATUS_GUI_ACTIVE) &&
            !(status & RDNA3_GRBM_STATUS_CP_BUSY) &&
            !(status & RDNA3_GRBM_STATUS_CP_COHERENCY_BUSY)) {
            return 0;
        }
        
        msleep(1);
    }
    
    pr_warn("rdna3_hal: GPU did not become idle within %d ms (status=0x%08x)\n", 
            timeout_ms, status);
    return -ETIMEDOUT;
}

/**
 * rdna3_hal_reset_compute_engines - Reset compute microengines
 * @hal_dev: HAL device context
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_hal_reset_compute_engines(struct rdna3_hal_device *hal_dev)
{
    uint32_t mec_cntl;
    int timeout = 1000;
    
    pr_info("rdna3_hal: Resetting compute engines\n");
    
    /* Halt both MEC engines */
    mec_cntl = RDNA3_CP_MEC_CNTL_MEC_ME1_HALT | RDNA3_CP_MEC_CNTL_MEC_ME2_HALT;
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_CP_MEC_CNTL, mec_cntl);
    
    /* Wait for halt to take effect */
    msleep(10);
    
    /* Invalidate instruction cache */
    mec_cntl |= RDNA3_CP_MEC_CNTL_MEC_INVALIDATE_ICACHE;
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_CP_MEC_CNTL, mec_cntl);
    
    /* Clear halt bits to restart engines */
    mec_cntl = 0;
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_CP_MEC_CNTL, mec_cntl);
    
    /* Wait for engines to become ready */
    while (timeout-- > 0) {
        uint32_t status = rdna3_hal_read_reg32(hal_dev, RDNA3_REG_CP_CPC_STATUS);
        if ((status & 0x3) == 0) {  /* Both engines ready */
            break;
        }
        msleep(1);
    }
    
    if (timeout <= 0) {
        pr_err("rdna3_hal: Compute engines failed to restart\n");
        return -ETIMEDOUT;
    }
    
    pr_info("rdna3_hal: Compute engines reset successfully\n");
    return 0;
}

/**
 * rdna3_hal_configure_shader_memory - Configure shader memory access
 * @hal_dev: HAL device context
 * 
 * This is where we tell the GPU: "You're allowed to do compute now"
 */
static void rdna3_hal_configure_shader_memory(struct rdna3_hal_device *hal_dev)
{
    uint32_t sh_mem_config = 0;
    
    pr_info("rdna3_hal: Configuring shader memory for compute\n");
    
    /* Enable compute memory access */
    sh_mem_config = (1 << RDNA3_SH_MEM_CONFIG_ENABLE_SHIFT);
    
    /* Configure data and instruction selection */
    sh_mem_config |= (2 << RDNA3_SH_MEM_CONFIG_DATA_SEL_SHIFT);  /* Use MTYPE */
    sh_mem_config |= (2 << RDNA3_SH_MEM_CONFIG_INST_SEL_SHIFT);  /* Use MTYPE */
    
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SH_MEM_CONFIG, sh_mem_config);
    
    /* Set up memory apertures */
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SH_MEM_APE1_BASE, 0x0);
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SH_MEM_APE1_LIMIT, 0xFFFFFFFF);
    
    pr_info("rdna3_hal: Shader memory configured for compute access\n");
}

/**
 * rdna3_hal_detect_active_cus - Detect which compute units are active
 * @hal_dev: HAL device context
 * 
 * Returns bitmask of active compute units
 */
static uint32_t rdna3_hal_detect_active_cus(struct rdna3_hal_device *hal_dev)
{
    uint32_t rb_backend_disable;
    uint32_t user_rb_backend_disable;
    uint32_t active_cu_mask = 0xFFFFFFFF;  /* Start with all enabled */
    
    /* Read render backend disable registers */
    rb_backend_disable = rdna3_hal_read_reg32(hal_dev, RDNA3_REG_CC_RB_BACKEND_DISABLE);
    user_rb_backend_disable = rdna3_hal_read_reg32(hal_dev, RDNA3_REG_GC_USER_RB_BACKEND_DISABLE);
    
    /* TODO: Parse disable masks to determine actual active CUs */
    /* This requires detailed knowledge of the CU-to-RB mapping */
    /* For now, assume all CUs are active (optimistic!) */
    
    pr_info("rdna3_hal: RB disable masks: CC=0x%08x, USER=0x%08x\n", 
            rb_backend_disable, user_rb_backend_disable);
    
    hal_dev->active_cu_mask = active_cu_mask;
    return active_cu_mask;
}

/**
 * rdna3_hal_configure_compute_units - Configure compute units for compute workloads
 * @hal_dev: HAL device context
 * @cu_mask: Bitmask of compute units to enable
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_hal_configure_compute_units(struct rdna3_hal_device *hal_dev, uint32_t cu_mask)
{
    uint32_t spi_config;
    
    if (!hal_dev) {
        return -EINVAL;
    }
    
    pr_info("rdna3_hal: Configuring compute units (mask=0x%08x)\n", cu_mask);
    
    /* Configure SPI (Shader Processor Input) for compute */
    spi_config = rdna3_hal_read_reg32(hal_dev, RDNA3_REG_SPI_CONFIG_CNTL);
    
    /* Enable compute mode */
    spi_config |= (1 << 0);  /* COMPUTE_MODE_EN */
    
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SPI_CONFIG_CNTL, spi_config);
    
    /* Configure resource reservations for compute */
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SPI_RESOURCE_RESERVE_CU_0, 0x0);
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SPI_RESOURCE_RESERVE_CU_1, 0x0);
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SPI_RESOURCE_RESERVE_EN_CU_0, cu_mask);
    rdna3_hal_write_reg32(hal_dev, RDNA3_REG_SPI_RESOURCE_RESERVE_EN_CU_1, cu_mask >> 32);
    
    hal_dev->active_cu_mask = cu_mask;
    hal_dev->compute_enabled = true;
    
    pr_info("rdna3_hal: Compute units configured successfully\n");
    return 0;
}

/**
 * rdna3_hal_enable_compute_mode - Enable compute mode on the GPU
 * @hal_dev: HAL device context
 * 
 * This is the money shot - where we tell AMD's silicon to ignore marketing
 */
int rdna3_hal_enable_compute_mode(struct rdna3_hal_device *hal_dev)
{
    uint32_t active_cu_mask;
    int ret;
    
    if (!hal_dev) {
        return -EINVAL;
    }
    
    if (hal_dev->compute_enabled) {
        pr_info("rdna3_hal: Compute mode already enabled\n");
        return 0;
    }
    
    pr_info("rdna3_hal: Enabling compute mode - telling your GPU it's allowed to compute!\n");
    
    /* Wait for GPU to be idle */
    ret = rdna3_hal_wait_for_idle(hal_dev, 1000);
    if (ret) {
        pr_warn("rdna3_hal: GPU not idle, proceeding anyway\n");
    }
    
    /* Reset compute engines */
    ret = rdna3_hal_reset_compute_engines(hal_dev);
    if (ret) {
        pr_err("rdna3_hal: Failed to reset compute engines: %d\n", ret);
        return ret;
    }
    
    /* Configure shader memory for compute access */
    rdna3_hal_configure_shader_memory(hal_dev);
    
    /* Detect active compute units */
    active_cu_mask = rdna3_hal_detect_active_cus(hal_dev);
    
    /* Configure compute units */
    ret = rdna3_hal_configure_compute_units(hal_dev, active_cu_mask);
    if (ret) {
        pr_err("rdna3_hal: Failed to configure compute units: %d\n", ret);
        return ret;
    }
    
    hal_dev->compute_enabled = true;
    
    pr_info("rdna3_hal: Compute mode enabled! Your consumer GPU is now a compute beast! 🚀\n");
    return 0;
}

/**
 * rdna3_hal_device_init - Initialize HAL device context
 * @pdev: PCI device
 * 
 * Returns HAL device context or NULL on failure
 */
struct rdna3_hal_device *rdna3_hal_device_init(struct pci_dev *pdev)
{
    struct rdna3_hal_device *hal_dev;
    
    if (!pdev) {
        return NULL;
    }
    
    hal_dev = kzalloc(sizeof(struct rdna3_hal_device), GFP_KERNEL);
    if (!hal_dev) {
        return NULL;
    }
    
    hal_dev->pdev = pdev;
    hal_dev->mmio_size = pci_resource_len(pdev, 5);  /* Register BAR */
    
    if (hal_dev->mmio_size == 0) {
        pr_err("rdna3_hal: No MMIO region found\n");
        kfree(hal_dev);
        return NULL;
    }
    
    hal_dev->mmio_base = pci_iomap(pdev, 5, hal_dev->mmio_size);
    if (!hal_dev->mmio_base) {
        pr_err("rdna3_hal: Failed to map MMIO region\n");
        kfree(hal_dev);
        return NULL;
    }
    
    hal_dev->initialized = true;
    hal_dev->compute_enabled = false;
    hal_dev->active_cu_mask = 0;
    hal_dev->register_reads = 0;
    hal_dev->register_writes = 0;
    hal_dev->last_error = 0;
    hal_dev->error_count = 0;
    
    pr_info("rdna3_hal: HAL device initialized (MMIO: %zu bytes)\n", hal_dev->mmio_size);
    return hal_dev;
}

/**
 * rdna3_hal_device_cleanup - Clean up HAL device context
 * @hal_dev: HAL device context
 */
void rdna3_hal_device_cleanup(struct rdna3_hal_device *hal_dev)
{
    if (!hal_dev) {
        return;
    }
    
    pr_info("rdna3_hal: Cleaning up HAL device\n");
    pr_info("rdna3_hal: Stats - Reads: %llu, Writes: %llu, Errors: %u\n",
            hal_dev->register_reads, hal_dev->register_writes, hal_dev->error_count);
    
    if (hal_dev->mmio_base) {
        pci_iounmap(hal_dev->pdev, hal_dev->mmio_base);
    }
    
    kfree(hal_dev);
}

/**
 * rdna3_hal_get_stats - Get HAL statistics
 * @hal_dev: HAL device context
 * @reads: Output for register read count
 * @writes: Output for register write count
 * @errors: Output for error count
 */
void rdna3_hal_get_stats(struct rdna3_hal_device *hal_dev, 
                        uint64_t *reads, uint64_t *writes, uint32_t *errors)
{
    if (!hal_dev) {
        return;
    }
    
    if (reads) *reads = hal_dev->register_reads;
    if (writes) *writes = hal_dev->register_writes;
    if (errors) *errors = hal_dev->error_count;
}

EXPORT_SYMBOL(rdna3_hal_device_init);
EXPORT_SYMBOL(rdna3_hal_device_cleanup);
EXPORT_SYMBOL(rdna3_hal_enable_compute_mode);
EXPORT_SYMBOL(rdna3_hal_configure_compute_units);
EXPORT_SYMBOL(rdna3_hal_get_stats);