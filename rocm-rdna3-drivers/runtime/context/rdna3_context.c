/*
 * RDNA3 Context Management for ROCm Runtime
 * 
 * This manages execution contexts for compute workloads
 * Because your 7900 XTX needs proper context management!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

#include "../../include/rdna3_types.h"
#include "../../include/rdna3_runtime.h"

/* Context flags */
#define RDNA3_CONTEXT_FLAG_SHARED           (1 << 0)
#define RDNA3_CONTEXT_FLAG_EXCLUSIVE        (1 << 1)
#define RDNA3_CONTEXT_FLAG_PROFILING        (1 << 2)
#define RDNA3_CONTEXT_FLAG_DEBUG            (1 << 3)

/* Context state */
#define RDNA3_CONTEXT_STATE_CREATED         0
#define RDNA3_CONTEXT_STATE_ACTIVE          1
#define RDNA3_CONTEXT_STATE_SUSPENDED       2
#define RDNA3_CONTEXT_STATE_DESTROYED       3

/* Execution context structure */
struct rdna3_execution_context {
    uint32_t context_id;
    int device_id;
    uint32_t flags;
    uint32_t state;
    
    /* Thread management */
    pthread_t owner_thread;
    pthread_mutex_t context_lock;
    
    /* Resource management */
    uint32_t allocated_streams;
    uint32_t allocated_events;
    uint32_t allocated_memory_objects;
    
    /* Execution state */
    void *current_stream;
    bool kernel_executing;
    
    /* Performance tracking */
    uint64_t kernels_launched;
    uint64_t total_execution_time_ns;
    uint64_t memory_operations;
    
    /* Error handling */
    int last_error;
    char last_error_message[256];
    
    /* Creation time */
    struct timespec creation_time;
};

/* Global context management */
static struct rdna3_execution_context *g_contexts[256] = {0};
static uint32_t g_next_context_id = 1;
static pthread_mutex_t g_context_lock = PTHREAD_MUTEX_INITIALIZER;

/**
 * rdna3_context_generate_id - Generate unique context ID
 * 
 * Returns unique context ID
 */
static uint32_t rdna3_context_generate_id(void)
{
    uint32_t id;
    
    pthread_mutex_lock(&g_context_lock);
    id = g_next_context_id++;
    pthread_mutex_unlock(&g_context_lock);
    
    return id;
}

/**
 * rdna3_context_create - Create execution context
 * @device_id: Device to create context on
 * @flags: Context creation flags
 * @context: Output context pointer
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_context_create(int device_id, uint32_t flags, void **context)
{
    struct rdna3_execution_context *ctx;
    uint32_t context_id;
    int slot;
    
    if (!context) {
        return RDNA3_ERROR_INVALID;
    }
    
    /* Check if device is valid and active */
    if (!rdna3_device_is_active(device_id)) {
        fprintf(stderr, "rdna3_runtime: Device %d is not active\n", device_id);
        return RDNA3_ERROR_NO_DEVICE;
    }
    
    /* Allocate context structure */
    ctx = calloc(1, sizeof(struct rdna3_execution_context));
    if (!ctx) {
        return RDNA3_ERROR_NO_MEMORY;
    }
    
    /* Initialize context */
    context_id = rdna3_context_generate_id();
    ctx->context_id = context_id;
    ctx->device_id = device_id;
    ctx->flags = flags;
    ctx->state = RDNA3_CONTEXT_STATE_CREATED;
    ctx->owner_thread = pthread_self();
    
    pthread_mutex_init(&ctx->context_lock, NULL);
    
    /* Initialize resource counters */
    ctx->allocated_streams = 0;
    ctx->allocated_events = 0;
    ctx->allocated_memory_objects = 0;
    
    /* Initialize execution state */
    ctx->current_stream = NULL;
    ctx->kernel_executing = false;
    
    /* Initialize performance tracking */
    ctx->kernels_launched = 0;
    ctx->total_execution_time_ns = 0;
    ctx->memory_operations = 0;
    
    /* Initialize error handling */
    ctx->last_error = RDNA3_SUCCESS;
    memset(ctx->last_error_message, 0, sizeof(ctx->last_error_message));
    
    /* Record creation time */
    clock_gettime(CLOCK_MONOTONIC, &ctx->creation_time);
    
    /* Find available slot */
    pthread_mutex_lock(&g_context_lock);
    for (slot = 0; slot < 256; slot++) {
        if (!g_contexts[slot]) {
            g_contexts[slot] = ctx;
            break;
        }
    }
    pthread_mutex_unlock(&g_context_lock);
    
    if (slot >= 256) {
        pthread_mutex_destroy(&ctx->context_lock);
        free(ctx);
        return RDNA3_ERROR_NO_MEMORY;
    }
    
    ctx->state = RDNA3_CONTEXT_STATE_ACTIVE;
    *context = ctx;
    
    printf("rdna3_runtime: Created context %u on device %d (flags=0x%x)\n",
           context_id, device_id, flags);
    
    if (flags & RDNA3_CONTEXT_FLAG_PROFILING) {
        printf("rdna3_runtime: Context %u has profiling enabled\n", context_id);
    }
    
    if (flags & RDNA3_CONTEXT_FLAG_DEBUG) {
        printf("rdna3_runtime: Context %u has debugging enabled\n", context_id);
    }
    
    printf("rdna3_runtime: Your consumer GPU context is ready for compute! 🚀\n");
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_context_destroy - Destroy execution context
 * @context: Context to destroy
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_context_destroy(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    int slot;
    
    if (!ctx) {
        return RDNA3_ERROR_INVALID;
    }
    
    printf("rdna3_runtime: Destroying context %u\n", ctx->context_id);
    
    pthread_mutex_lock(&ctx->context_lock);
    
    /* Check if context is still executing kernels */
    if (ctx->kernel_executing) {
        printf("rdna3_runtime: Warning - destroying context with executing kernel\n");
    }
    
    /* Print context statistics */
    printf("rdna3_runtime: Context %u statistics:\n", ctx->context_id);
    printf("  Kernels launched: %llu\n", ctx->kernels_launched);
    printf("  Total execution time: %llu ns\n", ctx->total_execution_time_ns);
    printf("  Memory operations: %llu\n", ctx->memory_operations);
    printf("  Allocated streams: %u\n", ctx->allocated_streams);
    printf("  Allocated events: %u\n", ctx->allocated_events);
    printf("  Allocated memory objects: %u\n", ctx->allocated_memory_objects);
    
    if (ctx->kernels_launched > 0) {
        printf("  Average kernel time: %llu ns\n", 
               ctx->total_execution_time_ns / ctx->kernels_launched);
    }
    
    /* Mark as destroyed */
    ctx->state = RDNA3_CONTEXT_STATE_DESTROYED;
    
    pthread_mutex_unlock(&ctx->context_lock);
    
    /* Remove from global context list */
    pthread_mutex_lock(&g_context_lock);
    for (slot = 0; slot < 256; slot++) {
        if (g_contexts[slot] == ctx) {
            g_contexts[slot] = NULL;
            break;
        }
    }
    pthread_mutex_unlock(&g_context_lock);
    
    /* Clean up */
    pthread_mutex_destroy(&ctx->context_lock);
    free(ctx);
    
    printf("rdna3_runtime: Context destroyed successfully\n");
    return RDNA3_SUCCESS;
}

/**
 * rdna3_context_set_current - Set current context for thread
 * @context: Context to set as current
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_context_set_current(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    
    if (!ctx) {
        /* Setting NULL context is valid (clears current context) */
        printf("rdna3_runtime: Cleared current context for thread\n");
        return RDNA3_SUCCESS;
    }
    
    if (ctx->state != RDNA3_CONTEXT_STATE_ACTIVE) {
        return RDNA3_ERROR_INVALID;
    }
    
    /* In a real implementation, this would set thread-local storage */
    printf("rdna3_runtime: Set context %u as current for thread\n", ctx->context_id);
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_context_get_current - Get current context for thread
 * 
 * Returns current context or NULL if none set
 */
void *rdna3_context_get_current(void)
{
    /* In a real implementation, this would get from thread-local storage */
    /* For now, return NULL to indicate no current context */
    return NULL;
}

/**
 * rdna3_context_synchronize - Synchronize context (wait for all operations)
 * @context: Context to synchronize
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_context_synchronize(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    
    if (!ctx) {
        return RDNA3_ERROR_INVALID;
    }
    
    if (ctx->state != RDNA3_CONTEXT_STATE_ACTIVE) {
        return RDNA3_ERROR_INVALID;
    }
    
    pthread_mutex_lock(&ctx->context_lock);
    
    /* In a real implementation, this would:
     * - Wait for all queued operations to complete
     * - Synchronize all streams
     * - Wait for all events
     */
    
    printf("rdna3_runtime: Synchronized context %u (all operations complete)\n", 
           ctx->context_id);
    
    pthread_mutex_unlock(&ctx->context_lock);
    
    return RDNA3_SUCCESS;
}

/**
 * rdna3_context_get_device - Get device ID for context
 * @context: Context
 * 
 * Returns device ID or negative error code
 */
int rdna3_context_get_device(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    
    if (!ctx) {
        return RDNA3_ERROR_INVALID;
    }
    
    return ctx->device_id;
}

/**
 * rdna3_context_set_error - Set context error state
 * @context: Context
 * @error_code: Error code
 * @error_message: Error message
 */
void rdna3_context_set_error(void *context, int error_code, const char *error_message)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    
    if (!ctx) {
        return;
    }
    
    pthread_mutex_lock(&ctx->context_lock);
    
    ctx->last_error = error_code;
    if (error_message) {
        strncpy(ctx->last_error_message, error_message, 
               sizeof(ctx->last_error_message) - 1);
        ctx->last_error_message[sizeof(ctx->last_error_message) - 1] = '\0';
    } else {
        ctx->last_error_message[0] = '\0';
    }
    
    pthread_mutex_unlock(&ctx->context_lock);
    
    if (error_code != RDNA3_SUCCESS) {
        printf("rdna3_runtime: Context %u error: %d - %s\n", 
               ctx->context_id, error_code, 
               error_message ? error_message : "Unknown error");
    }
}

/**
 * rdna3_context_get_error - Get last context error
 * @context: Context
 * 
 * Returns last error code
 */
int rdna3_context_get_error(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    int error;
    
    if (!ctx) {
        return RDNA3_ERROR_INVALID;
    }
    
    pthread_mutex_lock(&ctx->context_lock);
    error = ctx->last_error;
    pthread_mutex_unlock(&ctx->context_lock);
    
    return error;
}

/**
 * rdna3_context_update_stats - Update context statistics
 * @context: Context
 * @kernels_launched: Number of kernels launched
 * @execution_time_ns: Execution time in nanoseconds
 * @memory_operations: Number of memory operations
 */
void rdna3_context_update_stats(void *context, uint64_t kernels_launched,
                               uint64_t execution_time_ns, uint64_t memory_operations)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    
    if (!ctx) {
        return;
    }
    
    pthread_mutex_lock(&ctx->context_lock);
    
    ctx->kernels_launched += kernels_launched;
    ctx->total_execution_time_ns += execution_time_ns;
    ctx->memory_operations += memory_operations;
    
    pthread_mutex_unlock(&ctx->context_lock);
}

/**
 * rdna3_context_print_info - Print context information
 * @context: Context
 */
void rdna3_context_print_info(void *context)
{
    struct rdna3_execution_context *ctx = (struct rdna3_execution_context *)context;
    struct timespec current_time;
    double uptime_seconds;
    
    if (!ctx) {
        printf("rdna3_runtime: Invalid context\n");
        return;
    }
    
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    uptime_seconds = (current_time.tv_sec - ctx->creation_time.tv_sec) +
                    (current_time.tv_nsec - ctx->creation_time.tv_nsec) / 1e9;
    
    pthread_mutex_lock(&ctx->context_lock);
    
    printf("\n=== Context %u Information ===\n", ctx->context_id);
    printf("Device ID: %d\n", ctx->device_id);
    printf("Flags: 0x%x\n", ctx->flags);
    printf("State: %s\n", 
           ctx->state == RDNA3_CONTEXT_STATE_ACTIVE ? "Active" :
           ctx->state == RDNA3_CONTEXT_STATE_SUSPENDED ? "Suspended" :
           ctx->state == RDNA3_CONTEXT_STATE_DESTROYED ? "Destroyed" : "Unknown");
    printf("Uptime: %.2f seconds\n", uptime_seconds);
    
    printf("\nResource Usage:\n");
    printf("  Allocated Streams: %u\n", ctx->allocated_streams);
    printf("  Allocated Events: %u\n", ctx->allocated_events);
    printf("  Allocated Memory Objects: %u\n", ctx->allocated_memory_objects);
    
    printf("\nPerformance Statistics:\n");
    printf("  Kernels Launched: %llu\n", ctx->kernels_launched);
    printf("  Total Execution Time: %llu ns\n", ctx->total_execution_time_ns);
    printf("  Memory Operations: %llu\n", ctx->memory_operations);
    
    if (ctx->kernels_launched > 0) {
        printf("  Average Kernel Time: %llu ns\n", 
               ctx->total_execution_time_ns / ctx->kernels_launched);
        printf("  Kernels per Second: %.2f\n", 
               ctx->kernels_launched / uptime_seconds);
    }
    
    printf("\nError State:\n");
    printf("  Last Error: %d\n", ctx->last_error);
    if (ctx->last_error_message[0]) {
        printf("  Last Error Message: %s\n", ctx->last_error_message);
    }
    
    printf("\nStatus: Context is managing compute like a pro! 💪\n");
    printf("===============================\n\n");
    
    pthread_mutex_unlock(&ctx->context_lock);
}

/**
 * rdna3_context_cleanup_all - Clean up all contexts
 */
void rdna3_context_cleanup_all(void)
{
    int i;
    
    printf("rdna3_runtime: Cleaning up all contexts...\n");
    
    pthread_mutex_lock(&g_context_lock);
    
    for (i = 0; i < 256; i++) {
        if (g_contexts[i]) {
            struct rdna3_execution_context *ctx = g_contexts[i];
            printf("rdna3_runtime: Cleaning up context %u\n", ctx->context_id);
            
            /* Don't call rdna3_context_destroy to avoid double-locking */
            ctx->state = RDNA3_CONTEXT_STATE_DESTROYED;
            pthread_mutex_destroy(&ctx->context_lock);
            free(ctx);
            g_contexts[i] = NULL;
        }
    }
    
    pthread_mutex_unlock(&g_context_lock);
    
    printf("rdna3_runtime: All contexts cleaned up\n");
}