#ifndef RDNA3_TYPES_H
#define RDNA3_TYPES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/list.h>
#include <linux/spinlock.h>
#else
#include <pthread.h>
#endif

/* RDNA3 Device Information */
struct rdna3_device_info {
    uint32_t device_id;
    uint32_t revision_id;
    char device_name[64];
    
    /* Compute capabilities */
    uint32_t compute_units;
    uint32_t simd_per_cu;
    uint32_t wavefront_size;
    uint32_t max_workgroup_size;
    uint32_t max_workgroups_per_cu;
    
    /* Memory hierarchy */
    uint64_t vram_size;
    uint32_t memory_bus_width;
    uint32_t memory_clock_mhz;
    uint32_t l2_cache_size;
    uint32_t l1_cache_size_per_cu;
    
    /* Performance characteristics */
    uint32_t base_clock_mhz;
    uint32_t boost_clock_mhz;
    uint32_t peak_fp32_ops_per_clock;
    uint32_t peak_fp16_ops_per_clock;
};

/* Memory Management Types */
enum rdna3_memory_type {
    RDNA3_MEMORY_VRAM = 0,
    RDNA3_MEMORY_GTT,
    RDNA3_MEMORY_SYSTEM,
    RDNA3_MEMORY_TYPE_MAX
};

struct rdna3_memory_pool {
    uint64_t base_address;
    uint64_t size;
    uint32_t memory_type;
    uint32_t alignment;
#ifdef __KERNEL__
    struct list_head free_blocks;
    struct list_head allocated_blocks;
    spinlock_t lock;
#else
    void *free_blocks;
    void *allocated_blocks;
    pthread_mutex_t lock;
#endif
};

struct rdna3_memory_block {
    uint64_t gpu_address;
    uint64_t cpu_address;
    size_t size;
    uint32_t flags;
    struct rdna3_memory_pool *pool;
#ifdef __KERNEL__
    struct list_head list;
#else
    void *list_next;
    void *list_prev;
#endif
};

/* Compute Queue Types */
struct rdna3_compute_queue {
    uint32_t queue_id;
    uint32_t priority;
    uint64_t doorbell_offset;
    uint64_t wptr;
    uint64_t rptr;
    
    void *device;  /* struct rdna3_device * */
    void *ring;    /* platform-specific ring buffer */
    
#ifdef __KERNEL__
    struct list_head pending_jobs;
    struct work_struct scheduler_work;
#else
    void *pending_jobs;
    pthread_t scheduler_thread;
#endif
    
    /* Performance monitoring */
    uint64_t jobs_submitted;
    uint64_t jobs_completed;
    uint64_t total_execution_time;
};

/* Error Handling Types */
enum rdna3_error_severity {
    RDNA3_ERROR_RECOVERABLE = 0,
    RDNA3_ERROR_DEVICE_RESET_REQUIRED,
    RDNA3_ERROR_FATAL
};

struct rdna3_error_handler {
    int (*handle_gpu_hang)(void *dev);
    int (*handle_memory_error)(void *dev, uint64_t address);
    int (*handle_thermal_event)(void *dev, uint32_t temperature);
    int (*handle_power_event)(void *dev, uint32_t power_state);
};

/* Common return codes */
#define RDNA3_SUCCESS           0
#define RDNA3_ERROR_INVALID     -1
#define RDNA3_ERROR_NO_MEMORY   -2
#define RDNA3_ERROR_NO_DEVICE   -3
#define RDNA3_ERROR_TIMEOUT     -4
#define RDNA3_ERROR_GPU_HANG    -5
#define RDNA3_ERROR_THERMAL     -6

/* Device IDs for RDNA3 consumer GPUs */
#define RDNA3_DEVICE_ID_7900XTX  0x744C
#define RDNA3_DEVICE_ID_7900XT   0x7448
#define RDNA3_DEVICE_ID_7800XT   0x7434
#define RDNA3_DEVICE_ID_7700XT   0x7424
#define RDNA3_DEVICE_ID_7600     0x7414

/* Useful macros */
#define RDNA3_ALIGN(x, a)       (((x) + (a) - 1) & ~((a) - 1))
#define RDNA3_DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))

#endif /* RDNA3_TYPES_H */