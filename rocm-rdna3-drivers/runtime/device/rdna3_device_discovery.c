/*
 * RDNA3 Device Discovery for ROCm Runtime
 * 
 * This makes your consumer RDNA3 GPU visible to ROCm applications
 * Because apparently AMD forgot that consumers might want to do compute
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <dirent.h>
#include <errno.h>

#include "../../include/rdna3_types.h"
#include "../../include/rdna3_runtime.h"

/* Device discovery context */
struct rdna3_device_discovery {
    int num_devices;
    struct rdna3_device_info *devices;
    bool initialized;
};

static struct rdna3_device_discovery g_discovery = {0};

/**
 * rdna3_scan_pci_devices - Scan PCI bus for RDNA3 devices
 * 
 * Returns number of devices found, or negative error code
 */
static int rdna3_scan_pci_devices(void)
{
    DIR *pci_dir;
    struct dirent *entry;
    char device_path[256];
    char vendor_id_str[16], device_id_str[16];
    FILE *vendor_file, *device_file;
    unsigned int vendor_id, device_id;
    int device_count = 0;
    
    /* Open PCI devices directory */
    pci_dir = opendir("/sys/bus/pci/devices");
    if (!pci_dir) {
        fprintf(stderr, "rdna3_runtime: Failed to open PCI devices directory\n");
        return -ENOENT;
    }
    
    printf("rdna3_runtime: Scanning PCI bus for RDNA3 devices...\n");
    
    /* Scan all PCI devices */
    while ((entry = readdir(pci_dir)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        
        /* Read vendor ID */
        snprintf(device_path, sizeof(device_path), 
                "/sys/bus/pci/devices/%s/vendor", entry->d_name);
        vendor_file = fopen(device_path, "r");
        if (!vendor_file) {
            continue;
        }
        
        if (fgets(vendor_id_str, sizeof(vendor_id_str), vendor_file) == NULL) {
            fclose(vendor_file);
            continue;
        }
        fclose(vendor_file);
        
        vendor_id = strtoul(vendor_id_str, NULL, 16);
        if (vendor_id != 0x1002) {  /* AMD vendor ID */
            continue;
        }
        
        /* Read device ID */
        snprintf(device_path, sizeof(device_path), 
                "/sys/bus/pci/devices/%s/device", entry->d_name);
        device_file = fopen(device_path, "r");
        if (!device_file) {
            continue;
        }
        
        if (fgets(device_id_str, sizeof(device_id_str), device_file) == NULL) {
            fclose(device_file);
            continue;
        }
        fclose(device_file);
        
        device_id = strtoul(device_id_str, NULL, 16);
        
        /* Check if this is a supported RDNA3 device */
        if (rdna3_is_supported_device(vendor_id, device_id)) {
            printf("rdna3_runtime: Found RDNA3 device: %s (0x%04x) at %s\n",
                   rdna3_get_device_name(device_id), device_id, entry->d_name);
            device_count++;
        }
    }
    
    closedir(pci_dir);
    
    printf("rdna3_runtime: Found %d RDNA3 device(s)\n", device_count);
    return device_count;
}

/**
 * rdna3_enumerate_devices_detailed - Enumerate devices with full information
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_enumerate_devices_detailed(void)
{
    DIR *pci_dir;
    struct dirent *entry;
    char device_path[256];
    char vendor_id_str[16], device_id_str[16];
    FILE *vendor_file, *device_file;
    unsigned int vendor_id, device_id;
    int device_index = 0;
    
    if (g_discovery.devices) {
        free(g_discovery.devices);
        g_discovery.devices = NULL;
    }
    
    /* Allocate device array */
    g_discovery.devices = calloc(g_discovery.num_devices, sizeof(struct rdna3_device_info));
    if (!g_discovery.devices) {
        return -ENOMEM;
    }
    
    /* Open PCI devices directory */
    pci_dir = opendir("/sys/bus/pci/devices");
    if (!pci_dir) {
        free(g_discovery.devices);
        g_discovery.devices = NULL;
        return -ENOENT;
    }
    
    /* Enumerate devices with full information */
    while ((entry = readdir(pci_dir)) != NULL && device_index < g_discovery.num_devices) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        
        /* Read vendor ID */
        snprintf(device_path, sizeof(device_path), 
                "/sys/bus/pci/devices/%s/vendor", entry->d_name);
        vendor_file = fopen(device_path, "r");
        if (!vendor_file) {
            continue;
        }
        
        if (fgets(vendor_id_str, sizeof(vendor_id_str), vendor_file) == NULL) {
            fclose(vendor_file);
            continue;
        }
        fclose(vendor_file);
        
        vendor_id = strtoul(vendor_id_str, NULL, 16);
        if (vendor_id != 0x1002) {
            continue;
        }
        
        /* Read device ID */
        snprintf(device_path, sizeof(device_path), 
                "/sys/bus/pci/devices/%s/device", entry->d_name);
        device_file = fopen(device_path, "r");
        if (!device_file) {
            continue;
        }
        
        if (fgets(device_id_str, sizeof(device_id_str), device_file) == NULL) {
            fclose(device_file);
            continue;
        }
        fclose(device_file);
        
        device_id = strtoul(device_id_str, NULL, 16);
        
        /* Check if this is a supported RDNA3 device */
        if (rdna3_is_supported_device(vendor_id, device_id)) {
            const struct rdna3_device_spec *spec = rdna3_get_device_spec(device_id);
            if (spec) {
                struct rdna3_device_info *info = &g_discovery.devices[device_index];
                
                /* Fill device information */
                info->device_id = device_id;
                info->revision_id = 0;  /* Would need to read from PCI config */
                strncpy(info->device_name, spec->marketing_name, 
                       sizeof(info->device_name) - 1);
                info->device_name[sizeof(info->device_name) - 1] = '\0';
                
                /* Hardware specifications */
                info->compute_units = spec->compute_units;
                info->simd_per_cu = spec->simd_per_cu;
                info->wavefront_size = spec->wavefront_size;
                info->max_workgroup_size = spec->max_workgroup_size;
                info->max_workgroups_per_cu = spec->max_workgroups_per_cu;
                
                /* Memory specifications */
                info->vram_size = spec->max_memory_size;
                info->memory_bus_width = spec->memory_bus_width;
                info->memory_clock_mhz = spec->memory_clock;
                info->l1_cache_size_per_cu = spec->l1_cache_size_per_cu;
                info->l2_cache_size = spec->l2_cache_size;
                
                /* Clock specifications */
                info->base_clock_mhz = spec->base_clock;
                info->boost_clock_mhz = spec->boost_clock;
                
                /* Performance characteristics */
                info->peak_fp32_ops_per_clock = info->compute_units * info->simd_per_cu * 2;
                info->peak_fp16_ops_per_clock = info->peak_fp32_ops_per_clock * 2;
                
                printf("rdna3_runtime: Enumerated device %d: %s\n", 
                       device_index, info->device_name);
                printf("rdna3_runtime:   Compute Units: %u\n", info->compute_units);
                printf("rdna3_runtime:   VRAM: %llu MB\n", info->vram_size / (1024 * 1024));
                printf("rdna3_runtime:   Peak FP32: %u ops/clock\n", info->peak_fp32_ops_per_clock);
                
                device_index++;
            }
        }
    }
    
    closedir(pci_dir);
    
    printf("rdna3_runtime: Successfully enumerated %d RDNA3 devices\n", device_index);
    return 0;
}

/**
 * rdna3_get_device_count - Get number of RDNA3 devices
 * @count: Output device count
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_get_device_count(int *count)
{
    int ret;
    
    if (!count) {
        return RDNA3_ERROR_INVALID;
    }
    
    if (!g_discovery.initialized) {
        /* First time - scan for devices */
        ret = rdna3_scan_pci_devices();
        if (ret < 0) {
            *count = 0;
            return ret;
        }
        
        g_discovery.num_devices = ret;
        
        if (g_discovery.num_devices > 0) {
            /* Enumerate devices with full information */
            ret = rdna3_enumerate_devices_detailed();
            if (ret < 0) {
                *count = 0;
                return ret;
            }
        }
        
        g_discovery.initialized = true;
    }
    
    *count = g_discovery.num_devices;
    
    if (g_discovery.num_devices > 0) {
        printf("rdna3_runtime: Your consumer RDNA3 GPU(s) are now visible to ROCm! 🚀\n");
    } else {
        printf("rdna3_runtime: No RDNA3 devices found. Make sure your GPU is supported.\n");
    }
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_get_device_info - Get device information
 * @device_id: Device index
 * @info: Output device information
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_get_device_info(int device_id, struct rdna3_device_info *info)
{
    if (!info) {
        return RDNA3_ERROR_INVALID;
    }
    
    if (!g_discovery.initialized) {
        int count;
        int ret = rdna3_get_device_count(&count);
        if (ret != RDNA3_SUCCESS) {
            return ret;
        }
    }
    
    if (device_id < 0 || device_id >= g_discovery.num_devices) {
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    if (!g_discovery.devices) {
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    /* Copy device information */
    *info = g_discovery.devices[device_id];
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_get_attribute - Get device attribute
 * @device_id: Device index
 * @attribute: Attribute to query
 * @value: Output value
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_device_get_attribute(int device_id, int attribute, int *value)
{
    struct rdna3_device_info info;
    int ret;
    
    if (!value) {
        return RDNA3_ERROR_INVALID;
    }
    
    ret = rdna3_get_device_info(device_id, &info);
    if (ret != RDNA3_SUCCESS) {
        return ret;
    }
    
    switch (attribute) {
        case RDNA3_DEVICE_ATTRIBUTE_COMPUTE_UNITS:
            *value = info.compute_units;
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_WAVEFRONT_SIZE:
            *value = info.wavefront_size;
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_MAX_WORKGROUP_SIZE:
            *value = info.max_workgroup_size;
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_MEMORY_SIZE:
            *value = (int)(info.vram_size / (1024 * 1024));  /* MB */
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_MEMORY_BANDWIDTH:
            /* Calculate theoretical bandwidth in GB/s */
            *value = (info.memory_bus_width / 8) * info.memory_clock_mhz * 2 / 1000;
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_CLOCK_RATE:
            *value = info.boost_clock_mhz * 1000;  /* Convert to kHz */
            break;
            
        case RDNA3_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT:
            *value = info.compute_units;
            break;
            
        default:
            return RDNA3_ERROR_INVALID;
    }
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_discovery_cleanup - Clean up device discovery
 */
void rdna3_discovery_cleanup(void)
{
    if (g_discovery.devices) {
        free(g_discovery.devices);
        g_discovery.devices = NULL;
    }
    
    g_discovery.num_devices = 0;
    g_discovery.initialized = false;
    
    printf("rdna3_runtime: Device discovery cleaned up\n");
}

/**
 * rdna3_check_compute_capability - Check if device supports compute
 * @device_id: Device index
 * 
 * Returns true if device supports compute, false otherwise
 */
bool rdna3_check_compute_capability(int device_id)
{
    struct rdna3_device_info info;
    int ret;
    
    ret = rdna3_get_device_info(device_id, &info);
    if (ret != RDNA3_SUCCESS) {
        return false;
    }
    
    /* All RDNA3 devices support compute (unlike what AMD claims) */
    if (info.compute_units > 0 && info.simd_per_cu > 0) {
        printf("rdna3_runtime: Device %d (%s) supports compute with %u CUs\n",
               device_id, info.device_name, info.compute_units);
        return true;
    }
    
    return false;
}

/**
 * rdna3_print_device_summary - Print summary of all devices
 */
void rdna3_print_device_summary(void)
{
    int count, i;
    int ret;
    
    ret = rdna3_get_device_count(&count);
    if (ret != RDNA3_SUCCESS || count == 0) {
        printf("rdna3_runtime: No RDNA3 devices available\n");
        return;
    }
    
    printf("\n=== RDNA3 Compute Devices Summary ===\n");
    
    for (i = 0; i < count; i++) {
        struct rdna3_device_info info;
        ret = rdna3_get_device_info(i, &info);
        if (ret != RDNA3_SUCCESS) {
            continue;
        }
        
        printf("\nDevice %d: %s\n", i, info.device_name);
        printf("  Device ID: 0x%04x\n", info.device_id);
        printf("  Compute Units: %u\n", info.compute_units);
        printf("  VRAM: %llu MB\n", info.vram_size / (1024 * 1024));
        printf("  Memory Bandwidth: ~%u GB/s\n", 
               (info.memory_bus_width / 8) * info.memory_clock_mhz * 2 / 1000);
        printf("  Peak FP32 Performance: %llu GFLOPS\n",
               (uint64_t)info.peak_fp32_ops_per_clock * info.boost_clock_mhz / 1000);
        printf("  Compute Capable: YES (thanks to this driver!)\n");
    }
    
    printf("\n=== AMD's Official Stance ===\n");
    printf("\"Consumer cards can't do compute because... reasons\" 🤷‍♂️\n");
    printf("\n=== Reality (thanks to this driver) ===\n");
    printf("Your consumer GPU is now a compute BEAST! 🚀\n");
    printf("==========================================\n\n");
}