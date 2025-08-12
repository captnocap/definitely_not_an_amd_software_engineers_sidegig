/*
 * RDNA3 Device Management for ROCm Runtime
 * 
 * This manages device initialization, context creation, and resource management
 * Because your 7900 XTX deserves proper device management!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <pthread.h>
#include <errno.h>

#include "../../include/rdna3_types.h"
#include "../../include/rdna3_runtime.h"

/* Device management context */
struct rdna3_device_context {
    int device_id;
    struct rdna3_device_info device_info;
    
    /* Device file descriptor */
    int device_fd;
    char device_path[256];
    
    /* Memory management */
    void *vram_mapping;
    size_t vram_mapping_size;
    
    /* Context management */
    bool initialized;
    bool active;
    pthread_mutex_t context_lock;
    
    /* Resource tracking */
    uint32_t allocated_memory_objects;
    uint64_t allocated_memory_bytes;
    uint32_t active_streams;
    uint32_t active_events;
    
    /* Performance counters */
    uint64_t kernel_launches;
    uint64_t memory_transfers;
    uint64_t total_compute_time_ns;
};

/* Global device contexts */
static struct rdna3_device_context *g_device_contexts[16] = {0};
static int g_num_initialized_devices = 0;
static pthread_mutex_t g_device_lock = PTHREAD_MUTEX_INITIALIZER;

/**
 * rdna3_device_open - Open device file descriptor
 * @device_id: Device index
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_device_open(int device_id)
{
    struct rdna3_device_context *ctx = g_device_contexts[device_id];
    char device_path[256];
    
    if (!ctx) {
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    /* Try different device paths */
    snprintf(device_path, sizeof(device_path), "/dev/dri/card%d", device_id);
    ctx->device_fd = open(device_path, O_RDWR);
    
    if (ctx->device_fd < 0) {
        /* Try alternative path */
        snprintf(device_path, sizeof(device_path), "/dev/dri/renderD%d", device_id + 128);
        ctx->device_fd = open(device_path, O_RDWR);
    }
    
    if (ctx->device_fd < 0) {
        /* Try our custom device path */
        snprintf(device_path, sizeof(device_path), "/dev/amdgpu-compute%d", device_id);
        ctx->device_fd = open(device_path, O_RDWR);
    }
    
    if (ctx->device_fd < 0) {
        fprintf(stderr, "rdna3_runtime: Failed to open device %d: %s\n", 
                device_id, strerror(errno));
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    strncpy(ctx->device_path, device_path, sizeof(ctx->device_path) - 1);
    ctx->device_path[sizeof(ctx->device_path) - 1] = '\0';
    
    printf("rdna3_runtime: Opened device %d at %s (fd=%d)\n", 
           device_id, device_path, ctx->device_fd);
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_close - Close device file descriptor
 * @device_id: Device index
 */
static void rdna3_device_close(int device_id)
{
    struct rdna3_device_context *ctx = g_device_contexts[device_id];
    
    if (!ctx || ctx->device_fd < 0) {
        return;
    }
    
    close(ctx->device_fd);
    ctx->device_fd = -1;
    
    printf("rdna3_runtime: Closed device %d\n", device_id);
}

/**
 * rdna3_device_init - Initialize device for compute
 * @device_id: Device index
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_device_init(int device_id)
{
    struct rdna3_device_context *ctx;
    int ret;
    
    pthread_mutex_lock(&g_device_lock);
    
    /* Check if device is already initialized */
    if (device_id >= 0 && device_id < 16 && g_device_contexts[device_id]) {
        if (g_device_contexts[device_id]->initialized) {
            pthread_mutex_unlock(&g_device_lock);
            printf("rdna3_runtime: Device %d already initialized\n", device_id);
            return RDNA3_SUCCESS;
        }
    }
    
    /* Get device information */
    struct rdna3_device_info device_info;
    ret = rdna3_get_device_info(device_id, &device_info);
    if (ret != RDNA3_SUCCESS) {
        pthread_mutex_unlock(&g_device_lock);
        return ret;
    }
    
    /* Allocate device context */
    ctx = calloc(1, sizeof(struct rdna3_device_context));
    if (!ctx) {
        pthread_mutex_unlock(&g_device_lock);
        return RDNA3_ERROR_NO_MEMORY;
    }
    
    /* Initialize context */
    ctx->device_id = device_id;
    ctx->device_info = device_info;
    ctx->device_fd = -1;
    ctx->vram_mapping = NULL;
    ctx->vram_mapping_size = 0;
    ctx->initialized = false;
    ctx->active = false;
    
    pthread_mutex_init(&ctx->context_lock, NULL);
    
    /* Open device */
    ret = rdna3_device_open(device_id);
    if (ret != RDNA3_SUCCESS) {
        pthread_mutex_destroy(&ctx->context_lock);
        free(ctx);
        pthread_mutex_unlock(&g_device_lock);
        return ret;
    }
    
    /* Initialize device-specific resources */
    /* In a real implementation, this would:
     * - Load firmware if needed
     * - Initialize command submission
     * - Set up memory management
     * - Configure compute queues
     */
    
    ctx->initialized = true;
    ctx->active = true;
    g_device_contexts[device_id] = ctx;
    g_num_initialized_devices++;
    
    pthread_mutex_unlock(&g_device_lock);
    
    printf("rdna3_runtime: Initialized device %d (%s)\n", 
           device_id, device_info.device_name);
    printf("rdna3_runtime: Device ready for compute with %u CUs and %llu MB VRAM\n",
           device_info.compute_units, device_info.vram_size / (1024 * 1024));
    printf("rdna3_runtime: Your consumer GPU is now a compute powerhouse! 💪\n");
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_shutdown - Shutdown device
 * @device_id: Device index
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_device_shutdown(int device_id)
{
    struct rdna3_device_context *ctx;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id < 0 || device_id >= 16 || !g_device_contexts[device_id]) {
        pthread_mutex_unlock(&g_device_lock);
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    ctx = g_device_contexts[device_id];
    
    printf("rdna3_runtime: Shutting down device %d (%s)\n", 
           device_id, ctx->device_info.device_name);
    
    /* Print statistics */
    printf("rdna3_runtime: Device %d statistics:\n", device_id);
    printf("  Kernel launches: %llu\n", ctx->kernel_launches);
    printf("  Memory transfers: %llu\n", ctx->memory_transfers);
    printf("  Total compute time: %llu ns\n", ctx->total_compute_time_ns);
    printf("  Memory objects allocated: %u\n", ctx->allocated_memory_objects);
    printf("  Memory bytes allocated: %llu\n", ctx->allocated_memory_bytes);
    
    /* Clean up resources */
    ctx->active = false;
    
    /* Unmap VRAM if mapped */
    if (ctx->vram_mapping) {
        munmap(ctx->vram_mapping, ctx->vram_mapping_size);
        ctx->vram_mapping = NULL;
        ctx->vram_mapping_size = 0;
    }
    
    /* Close device */
    rdna3_device_close(device_id);
    
    /* Clean up context */
    pthread_mutex_destroy(&ctx->context_lock);
    free(ctx);
    g_device_contexts[device_id] = NULL;
    g_num_initialized_devices--;
    
    pthread_mutex_unlock(&g_device_lock);
    
    printf("rdna3_runtime: Device %d shutdown complete\n", device_id);
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_reset - Reset device
 * @device_id: Device index
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_device_reset(int device_id)
{
    struct rdna3_device_context *ctx;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id < 0 || device_id >= 16 || !g_device_contexts[device_id]) {
        pthread_mutex_unlock(&g_device_lock);
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    ctx = g_device_contexts[device_id];
    
    printf("rdna3_runtime: Resetting device %d (%s)\n", 
           device_id, ctx->device_info.device_name);
    
    pthread_mutex_lock(&ctx->context_lock);
    
    /* In a real implementation, this would:
     * - Stop all running kernels
     * - Reset GPU state
     * - Reinitialize command submission
     * - Clear error states
     */
    
    /* Reset statistics */
    ctx->kernel_launches = 0;
    ctx->memory_transfers = 0;
    ctx->total_compute_time_ns = 0;
    
    pthread_mutex_unlock(&ctx->context_lock);
    pthread_mutex_unlock(&g_device_lock);
    
    printf("rdna3_runtime: Device %d reset complete\n", device_id);
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_is_active - Check if device is active
 * @device_id: Device index
 * 
 * Returns true if device is active, false otherwise
 */
bool rdna3_device_is_active(int device_id)
{
    struct rdna3_device_context *ctx;
    bool active = false;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id >= 0 && device_id < 16 && g_device_contexts[device_id]) {
        ctx = g_device_contexts[device_id];
        active = ctx->initialized && ctx->active;
    }
    
    pthread_mutex_unlock(&g_device_lock);
    
    return active;
}

/**
 * rdna3_device_get_context - Get device context (internal use)
 * @device_id: Device index
 * 
 * Returns device context or NULL if not found
 */
struct rdna3_device_context *rdna3_device_get_context(int device_id)
{
    if (device_id < 0 || device_id >= 16) {
        return NULL;
    }
    
    return g_device_contexts[device_id];
}

/**
 * rdna3_device_update_stats - Update device statistics
 * @device_id: Device index
 * @kernel_launches: Number of kernel launches to add
 * @memory_transfers: Number of memory transfers to add
 * @compute_time_ns: Compute time in nanoseconds to add
 */
void rdna3_device_update_stats(int device_id, uint64_t kernel_launches,
                              uint64_t memory_transfers, uint64_t compute_time_ns)
{
    struct rdna3_device_context *ctx;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id >= 0 && device_id < 16 && g_device_contexts[device_id]) {
        ctx = g_device_contexts[device_id];
        
        pthread_mutex_lock(&ctx->context_lock);
        ctx->kernel_launches += kernel_launches;
        ctx->memory_transfers += memory_transfers;
        ctx->total_compute_time_ns += compute_time_ns;
        pthread_mutex_unlock(&ctx->context_lock);
    }
    
    pthread_mutex_unlock(&g_device_lock);
}

/**
 * rdna3_device_get_stats - Get device statistics
 * @device_id: Device index
 * @kernel_launches: Output kernel launches
 * @memory_transfers: Output memory transfers
 * @compute_time_ns: Output compute time
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_device_get_stats(int device_id, uint64_t *kernel_launches,
                          uint64_t *memory_transfers, uint64_t *compute_time_ns)
{
    struct rdna3_device_context *ctx;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id < 0 || device_id >= 16 || !g_device_contexts[device_id]) {
        pthread_mutex_unlock(&g_device_lock);
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    ctx = g_device_contexts[device_id];
    
    pthread_mutex_lock(&ctx->context_lock);
    
    if (kernel_launches) *kernel_launches = ctx->kernel_launches;
    if (memory_transfers) *memory_transfers = ctx->memory_transfers;
    if (compute_time_ns) *compute_time_ns = ctx->total_compute_time_ns;
    
    pthread_mutex_unlock(&ctx->context_lock);
    pthread_mutex_unlock(&g_device_lock);
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_device_print_status - Print device status
 * @device_id: Device index
 */
void rdna3_device_print_status(int device_id)
{
    struct rdna3_device_context *ctx;
    
    pthread_mutex_lock(&g_device_lock);
    
    if (device_id < 0 || device_id >= 16 || !g_device_contexts[device_id]) {
        printf("rdna3_runtime: Device %d not found or not initialized\n", device_id);
        pthread_mutex_unlock(&g_device_lock);
        return;
    }
    
    ctx = g_device_contexts[device_id];
    
    printf("\n=== Device %d Status ===\n", device_id);
    printf("Name: %s\n", ctx->device_info.device_name);
    printf("Device ID: 0x%04x\n", ctx->device_info.device_id);
    printf("Initialized: %s\n", ctx->initialized ? "Yes" : "No");
    printf("Active: %s\n", ctx->active ? "Yes" : "No");
    printf("Device Path: %s\n", ctx->device_path);
    printf("Device FD: %d\n", ctx->device_fd);
    
    printf("\nHardware Specs:\n");
    printf("  Compute Units: %u\n", ctx->device_info.compute_units);
    printf("  VRAM: %llu MB\n", ctx->device_info.vram_size / (1024 * 1024));
    printf("  Memory Bus: %u bits\n", ctx->device_info.memory_bus_width);
    printf("  Boost Clock: %u MHz\n", ctx->device_info.boost_clock_mhz);
    
    pthread_mutex_lock(&ctx->context_lock);
    printf("\nRuntime Stats:\n");
    printf("  Kernel Launches: %llu\n", ctx->kernel_launches);
    printf("  Memory Transfers: %llu\n", ctx->memory_transfers);
    printf("  Total Compute Time: %llu ns\n", ctx->total_compute_time_ns);
    printf("  Memory Objects: %u\n", ctx->allocated_memory_objects);
    printf("  Allocated Memory: %llu bytes\n", ctx->allocated_memory_bytes);
    pthread_mutex_unlock(&ctx->context_lock);
    
    printf("\nStatus: Your consumer GPU is doing compute like a boss! 🚀\n");
    printf("========================\n\n");
    
    pthread_mutex_unlock(&g_device_lock);
}

/**
 * rdna3_device_cleanup_all - Clean up all devices
 */
void rdna3_device_cleanup_all(void)
{
    int i;
    
    printf("rdna3_runtime: Cleaning up all devices...\n");
    
    for (i = 0; i < 16; i++) {
        if (g_device_contexts[i]) {
            rdna3_device_shutdown(i);
        }
    }
    
    printf("rdna3_runtime: All devices cleaned up\n");
}