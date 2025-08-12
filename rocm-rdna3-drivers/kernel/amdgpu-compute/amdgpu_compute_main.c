/*
 * AMDGPU Compute Extensions for RDNA3 Consumer GPUs
 * 
 * This module extends the existing AMDGPU driver to enable compute functionality
 * on consumer RDNA3 GPUs. Because apparently AMD thinks your 7900 XTX shouldn't
 * be allowed to do math.
 * 
 * License: MIT (because open source fixes corporate nonsense)
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/pci.h>
#include <linux/slab.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include "rdna3_device_ids.h"
#include "../rdna3-hal/rdna3_registers.h"
#include "../../include/rdna3_types.h"

#define DRIVER_NAME "amdgpu-compute"
#define DRIVER_VERSION "1.0.0"
#define DRIVER_DESCRIPTION "RDNA3 Compute Extensions - Unleashing Consumer GPU Power"

/* Module parameters */
static bool enable_compute = true;
module_param(enable_compute, bool, 0644);
MODULE_PARM_DESC(enable_compute, "Enable compute functionality on consumer RDNA3 GPUs");

static bool force_enable = false;
module_param(force_enable, bool, 0644);
MODULE_PARM_DESC(force_enable, "Force enable compute even on untested hardware (DANGEROUS!)");

static int max_compute_queues = 64;
module_param(max_compute_queues, int, 0644);
MODULE_PARM_DESC(max_compute_queues, "Maximum number of compute queues per device");

/* Global device list */
static LIST_HEAD(amdgpu_compute_devices);
static DEFINE_MUTEX(device_list_lock);
static int device_count = 0;

/* Device context structure */
struct amdgpu_compute_device {
    struct list_head list;
    struct pci_dev *pdev;
    struct rdna3_device_info device_info;
    
    /* HAL components */
    struct rdna3_hal_device *hal_device;
    struct rdna3_cu_manager *cu_manager;
    struct rdna3_memory_hal *memory_hal;
    
    /* Compute queues */
    struct rdna3_compute_queue **compute_queues;
    int num_active_queues;
    int max_queues;
    
    /* Device state */
    bool compute_enabled;
    bool initialized;
    atomic_t ref_count;
    
    /* Statistics */
    uint64_t jobs_submitted;
    uint64_t jobs_completed;
    uint64_t compute_time_ns;
    
    /* Proc filesystem entry */
    struct proc_dir_entry *proc_entry;
};

/**
 * amdgpu_compute_show_info - Show device info in /proc
 */
static int amdgpu_compute_show_info(struct seq_file *m, void *v)
{
    struct amdgpu_compute_device *adev = m->private;
    struct rdna3_cu_stats cu_stats;
    struct rdna3_memory_stats mem_stats;
    uint64_t hal_reads, hal_writes;
    uint32_t hal_errors;
    
    if (!adev) {
        return -EINVAL;
    }
    
    seq_printf(m, "RDNA3 Compute Device Information\n");
    seq_printf(m, "================================\n\n");
    
    /* Device identification */
    seq_printf(m, "Device: %s\n", adev->device_info.device_name);
    seq_printf(m, "Device ID: 0x%04x\n", adev->device_info.device_id);
    seq_printf(m, "Revision: 0x%02x\n", adev->device_info.revision_id);
    seq_printf(m, "Compute Enabled: %s\n", adev->compute_enabled ? "Yes" : "No");
    seq_printf(m, "\n");
    
    /* Hardware specifications */
    seq_printf(m, "Hardware Specifications:\n");
    seq_printf(m, "  Compute Units: %u\n", adev->device_info.compute_units);
    seq_printf(m, "  SIMD per CU: %u\n", adev->device_info.simd_per_cu);
    seq_printf(m, "  Wavefront Size: %u\n", adev->device_info.wavefront_size);
    seq_printf(m, "  VRAM Size: %llu MB\n", adev->device_info.vram_size / (1024 * 1024));
    seq_printf(m, "  Memory Bus Width: %u bits\n", adev->device_info.memory_bus_width);
    seq_printf(m, "  Base Clock: %u MHz\n", adev->device_info.base_clock_mhz);
    seq_printf(m, "  Boost Clock: %u MHz\n", adev->device_info.boost_clock_mhz);
    seq_printf(m, "\n");
    
    /* Performance characteristics */
    seq_printf(m, "Performance Characteristics:\n");
    seq_printf(m, "  Peak FP32 Ops/Clock: %u\n", adev->device_info.peak_fp32_ops_per_clock);
    seq_printf(m, "  Peak FP16 Ops/Clock: %u\n", adev->device_info.peak_fp16_ops_per_clock);
    seq_printf(m, "  Theoretical FP32 GFLOPS: %llu\n", 
               (uint64_t)adev->device_info.peak_fp32_ops_per_clock * 
               adev->device_info.boost_clock_mhz / 1000);
    seq_printf(m, "\n");
    
    /* Queue information */
    seq_printf(m, "Compute Queues:\n");
    seq_printf(m, "  Active Queues: %d\n", adev->num_active_queues);
    seq_printf(m, "  Maximum Queues: %d\n", adev->max_queues);
    seq_printf(m, "\n");
    
    /* Job statistics */
    seq_printf(m, "Job Statistics:\n");
    seq_printf(m, "  Jobs Submitted: %llu\n", adev->jobs_submitted);
    seq_printf(m, "  Jobs Completed: %llu\n", adev->jobs_completed);
    seq_printf(m, "  Total Compute Time: %llu ns\n", adev->compute_time_ns);
    if (adev->jobs_completed > 0) {
        seq_printf(m, "  Average Job Time: %llu ns\n", 
                   adev->compute_time_ns / adev->jobs_completed);
    }
    seq_printf(m, "\n");
    
    /* HAL statistics */
    if (adev->hal_device) {
        rdna3_hal_get_stats(adev->hal_device, &hal_reads, &hal_writes, &hal_errors);
        seq_printf(m, "HAL Statistics:\n");
        seq_printf(m, "  Register Reads: %llu\n", hal_reads);
        seq_printf(m, "  Register Writes: %llu\n", hal_writes);
        seq_printf(m, "  HAL Errors: %u\n", hal_errors);
        seq_printf(m, "\n");
    }
    
    /* CU statistics */
    if (adev->cu_manager) {
        rdna3_cu_get_performance_stats(adev->cu_manager, &cu_stats);
        seq_printf(m, "Compute Unit Statistics:\n");
        seq_printf(m, "  Total CUs: %u\n", cu_stats.total_cus);
        seq_printf(m, "  Active CUs: %u\n", cu_stats.active_cus);
        seq_printf(m, "  Average Utilization: %u%%\n", cu_stats.average_utilization);
        seq_printf(m, "  Wavefronts Dispatched: %llu\n", cu_stats.total_wavefronts_dispatched);
        seq_printf(m, "  Instructions Executed: %llu\n", cu_stats.total_instructions_executed);
        seq_printf(m, "\n");
    }
    
    /* Memory statistics */
    if (adev->memory_hal) {
        rdna3_mem_get_stats(adev->memory_hal, &mem_stats);
        seq_printf(m, "Memory Statistics:\n");
        seq_printf(m, "  VRAM Total: %llu MB\n", mem_stats.vram_total / (1024 * 1024));
        seq_printf(m, "  VRAM Allocated: %llu MB\n", mem_stats.vram_allocated / (1024 * 1024));
        seq_printf(m, "  VRAM Free: %llu MB\n", mem_stats.vram_free / (1024 * 1024));
        seq_printf(m, "  VRAM Allocations: %llu\n", mem_stats.vram_allocations);
        seq_printf(m, "  Memory Bandwidth Utilization: %u%%\n", mem_stats.memory_bandwidth_utilization);
        seq_printf(m, "\n");
    }
    
    seq_printf(m, "Status: Your consumer GPU is now a compute beast! 🚀\n");
    
    return 0;
}

static int amdgpu_compute_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, amdgpu_compute_show_info, PDE_DATA(inode));
}

static const struct proc_ops amdgpu_compute_proc_ops = {
    .proc_open = amdgpu_compute_proc_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

/**
 * amdgpu_compute_create_proc_entry - Create /proc entry for device
 */
static int amdgpu_compute_create_proc_entry(struct amdgpu_compute_device *adev)
{
    char proc_name[64];
    
    snprintf(proc_name, sizeof(proc_name), "amdgpu-compute-%04x", adev->device_info.device_id);
    
    adev->proc_entry = proc_create_data(proc_name, 0444, NULL, 
                                       &amdgpu_compute_proc_ops, adev);
    if (!adev->proc_entry) {
        pr_err("amdgpu_compute: Failed to create /proc entry for device\n");
        return -ENOMEM;
    }
    
    pr_info("amdgpu_compute: Created /proc/%s\n", proc_name);
    return 0;
}

/**
 * amdgpu_compute_remove_proc_entry - Remove /proc entry for device
 */
static void amdgpu_compute_remove_proc_entry(struct amdgpu_compute_device *adev)
{
    if (adev->proc_entry) {
        proc_remove(adev->proc_entry);
        adev->proc_entry = NULL;
    }
}

/**
 * amdgpu_compute_init_device - Initialize compute functionality for device
 */
static int amdgpu_compute_init_device(struct amdgpu_compute_device *adev)
{
    int ret;
    
    pr_info("amdgpu_compute: Initializing compute for %s\n", adev->device_info.device_name);
    
    /* Initialize HAL device */
    adev->hal_device = rdna3_hal_device_init(adev->pdev);
    if (!adev->hal_device) {
        pr_err("amdgpu_compute: Failed to initialize HAL device\n");
        return -ENOMEM;
    }
    
    /* Initialize memory HAL */
    adev->memory_hal = rdna3_memory_hal_init(adev->hal_device->mmio_base, &adev->pdev->dev);
    if (!adev->memory_hal) {
        pr_err("amdgpu_compute: Failed to initialize memory HAL\n");
        rdna3_hal_device_cleanup(adev->hal_device);
        return -ENOMEM;
    }
    
    /* Initialize CU manager */
    adev->cu_manager = rdna3_cu_manager_init(adev->hal_device->mmio_base, &adev->device_info);
    if (!adev->cu_manager) {
        pr_err("amdgpu_compute: Failed to initialize CU manager\n");
        rdna3_memory_hal_cleanup(adev->memory_hal);
        rdna3_hal_device_cleanup(adev->hal_device);
        return -ENOMEM;
    }
    
    /* Enable compute mode */
    ret = rdna3_hal_enable_compute_mode(adev->hal_device);
    if (ret) {
        pr_err("amdgpu_compute: Failed to enable compute mode: %d\n", ret);
        goto cleanup;
    }
    
    /* Optimize for ML workloads */
    ret = rdna3_cu_optimize_for_ml_workloads(adev->cu_manager);
    if (ret) {
        pr_err("amdgpu_compute: Failed to optimize for ML workloads: %d\n", ret);
        goto cleanup;
    }
    
    /* Optimize memory subsystem */
    ret = rdna3_mem_optimize_for_compute(adev->memory_hal);
    if (ret) {
        pr_err("amdgpu_compute: Failed to optimize memory subsystem: %d\n", ret);
        goto cleanup;
    }
    
    /* Initialize compute queues */
    adev->max_queues = min(max_compute_queues, (int)adev->device_info.compute_units * 8);
    adev->compute_queues = kzalloc(adev->max_queues * sizeof(struct rdna3_compute_queue *), 
                                  GFP_KERNEL);
    if (!adev->compute_queues) {
        ret = -ENOMEM;
        goto cleanup;
    }
    
    adev->num_active_queues = 0;
    adev->compute_enabled = true;
    adev->initialized = true;
    
    /* Create /proc entry */
    ret = amdgpu_compute_create_proc_entry(adev);
    if (ret) {
        pr_warn("amdgpu_compute: Failed to create /proc entry, continuing anyway\n");
    }
    
    pr_info("amdgpu_compute: %s is now ready for compute workloads!\n", 
            adev->device_info.device_name);
    pr_info("amdgpu_compute: Unlocked %u compute units with %llu MB VRAM\n",
            adev->device_info.compute_units, adev->device_info.vram_size / (1024 * 1024));
    
    return 0;
    
cleanup:
    if (adev->compute_queues) {
        kfree(adev->compute_queues);
        adev->compute_queues = NULL;
    }
    rdna3_cu_manager_cleanup(adev->cu_manager);
    rdna3_memory_hal_cleanup(adev->memory_hal);
    rdna3_hal_device_cleanup(adev->hal_device);
    return ret;
}

/**
 * amdgpu_compute_cleanup_device - Clean up compute functionality
 */
static void amdgpu_compute_cleanup_device(struct amdgpu_compute_device *adev)
{
    if (!adev) {
        return;
    }
    
    pr_info("amdgpu_compute: Cleaning up %s\n", adev->device_info.device_name);
    
    /* Remove /proc entry */
    amdgpu_compute_remove_proc_entry(adev);
    
    /* Clean up compute queues */
    if (adev->compute_queues) {
        kfree(adev->compute_queues);
        adev->compute_queues = NULL;
    }
    
    /* Clean up HAL components */
    rdna3_cu_manager_cleanup(adev->cu_manager);
    rdna3_memory_hal_cleanup(adev->memory_hal);
    rdna3_hal_device_cleanup(adev->hal_device);
    
    adev->compute_enabled = false;
    adev->initialized = false;
}

/**
 * amdgpu_compute_probe - Probe function for PCI device
 */
static int amdgpu_compute_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    struct amdgpu_compute_device *adev;
    int ret;
    
    if (!enable_compute && !force_enable) {
        pr_info("amdgpu_compute: Compute functionality disabled by module parameter\n");
        return -ENODEV;
    }
    
    pr_info("amdgpu_compute: Probing device %s (0x%04x)\n",
            rdna3_get_device_name(pdev->device), pdev->device);
    
    /* Allocate device context */
    adev = kzalloc(sizeof(struct amdgpu_compute_device), GFP_KERNEL);
    if (!adev) {
        return -ENOMEM;
    }
    
    adev->pdev = pdev;
    atomic_set(&adev->ref_count, 1);
    
    /* Detect device capabilities */
    ret = rdna3_detect_device_capabilities(pdev, &adev->device_info);
    if (ret) {
        pr_err("amdgpu_compute: Failed to detect device capabilities: %d\n", ret);
        kfree(adev);
        return ret;
    }
    
    /* Initialize compute functionality */
    ret = amdgpu_compute_init_device(adev);
    if (ret) {
        pr_err("amdgpu_compute: Failed to initialize compute: %d\n", ret);
        kfree(adev);
        return ret;
    }
    
    /* Add to global device list */
    mutex_lock(&device_list_lock);
    list_add_tail(&adev->list, &amdgpu_compute_devices);
    device_count++;
    mutex_unlock(&device_list_lock);
    
    /* Store in PCI device data */
    pci_set_drvdata(pdev, adev);
    
    pr_info("amdgpu_compute: Successfully enabled compute on %s\n", 
            adev->device_info.device_name);
    pr_info("amdgpu_compute: AMD's artificial limitations have been BYPASSED! 🎉\n");
    
    return 0;
}

/**
 * amdgpu_compute_remove - Remove function for PCI device
 */
static void amdgpu_compute_remove(struct pci_dev *pdev)
{
    struct amdgpu_compute_device *adev = pci_get_drvdata(pdev);
    
    if (!adev) {
        return;
    }
    
    pr_info("amdgpu_compute: Removing device %s\n", adev->device_info.device_name);
    
    /* Remove from global list */
    mutex_lock(&device_list_lock);
    list_del(&adev->list);
    device_count--;
    mutex_unlock(&device_list_lock);
    
    /* Clean up device */
    amdgpu_compute_cleanup_device(adev);
    
    /* Clear PCI data */
    pci_set_drvdata(pdev, NULL);
    
    kfree(adev);
    
    pr_info("amdgpu_compute: Device removed\n");
}

/* PCI driver structure */
static struct pci_driver amdgpu_compute_driver = {
    .name = DRIVER_NAME,
    .id_table = rdna3_pci_ids,
    .probe = amdgpu_compute_probe,
    .remove = amdgpu_compute_remove,
};

/**
 * amdgpu_compute_init - Module initialization
 */
static int __init amdgpu_compute_init(void)
{
    int ret;
    
    pr_info("amdgpu_compute: Loading RDNA3 Compute Extensions v%s\n", DRIVER_VERSION);
    pr_info("amdgpu_compute: %s\n", DRIVER_DESCRIPTION);
    pr_info("amdgpu_compute: Preparing to unleash consumer GPU compute power!\n");
    
    if (!enable_compute) {
        pr_info("amdgpu_compute: Compute functionality disabled\n");
        return -ENODEV;
    }
    
    /* Register PCI driver */
    ret = pci_register_driver(&amdgpu_compute_driver);
    if (ret) {
        pr_err("amdgpu_compute: Failed to register PCI driver: %d\n", ret);
        return ret;
    }
    
    pr_info("amdgpu_compute: Module loaded successfully\n");
    pr_info("amdgpu_compute: Ready to show AMD how consumer compute should work!\n");
    
    return 0;
}

/**
 * amdgpu_compute_exit - Module cleanup
 */
static void __exit amdgpu_compute_exit(void)
{
    pr_info("amdgpu_compute: Unloading RDNA3 Compute Extensions\n");
    
    /* Unregister PCI driver */
    pci_unregister_driver(&amdgpu_compute_driver);
    
    pr_info("amdgpu_compute: Module unloaded\n");
    pr_info("amdgpu_compute: Thanks for using the BETTER way to do RDNA3 compute!\n");
}

module_init(amdgpu_compute_init);
module_exit(amdgpu_compute_exit);

MODULE_LICENSE("MIT");
MODULE_AUTHOR("Definitely Not AMD Engineers");
MODULE_DESCRIPTION(DRIVER_DESCRIPTION);
MODULE_VERSION(DRIVER_VERSION);
MODULE_ALIAS("pci:v00001002d0000744C*");  /* 7900 XTX */
MODULE_ALIAS("pci:v00001002d00007448*");  /* 7900 XT */
MODULE_ALIAS("pci:v00001002d00007434*");  /* 7800 XT */
MODULE_ALIAS("pci:v00001002d00007424*");  /* 7700 XT */
MODULE_ALIAS("pci:v00001002d00007414*");  /* 7600 */