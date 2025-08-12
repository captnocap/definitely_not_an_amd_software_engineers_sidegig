#ifndef RDNA3_RUNTIME_H
#define RDNA3_RUNTIME_H

#include "rdna3_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Device Management API */
int rdna3_get_device_count(int *count);
int rdna3_get_device_info(int device_id, struct rdna3_device_info *info);
int rdna3_device_init(int device_id);
int rdna3_device_shutdown(int device_id);
int rdna3_device_reset(int device_id);

/* Memory Management API */
int rdna3_malloc(void **ptr, size_t size, int device_id);
int rdna3_free(void *ptr, int device_id);
int rdna3_memcpy(void *dst, const void *src, size_t count, int kind, int device_id);
int rdna3_memset(void *ptr, int value, size_t count, int device_id);

/* Memory copy kinds */
#define RDNA3_MEMCPY_HOST_TO_DEVICE   0
#define RDNA3_MEMCPY_DEVICE_TO_HOST   1
#define RDNA3_MEMCPY_DEVICE_TO_DEVICE 2
#define RDNA3_MEMCPY_HOST_TO_HOST     3

/* Compute Queue Management */
int rdna3_queue_create(int device_id, uint32_t priority, void **queue);
int rdna3_queue_destroy(void *queue);
int rdna3_queue_submit(void *queue, void *kernel, void **args, size_t *arg_sizes, int num_args);
int rdna3_queue_synchronize(void *queue);

/* Kernel Execution */
struct rdna3_kernel_launch_params {
    uint32_t grid_dim_x, grid_dim_y, grid_dim_z;
    uint32_t block_dim_x, block_dim_y, block_dim_z;
    size_t shared_memory_size;
    void *stream;
};

int rdna3_kernel_launch(void *kernel, struct rdna3_kernel_launch_params *params, 
                        void **args, size_t *arg_sizes, int num_args);

/* Event and Synchronization */
int rdna3_event_create(void **event);
int rdna3_event_destroy(void *event);
int rdna3_event_record(void *event, void *queue);
int rdna3_event_synchronize(void *event);
int rdna3_event_elapsed_time(float *ms, void *start_event, void *end_event);

/* Stream Management */
int rdna3_stream_create(void **stream);
int rdna3_stream_destroy(void *stream);
int rdna3_stream_synchronize(void *stream);

/* Error Handling */
const char *rdna3_get_error_string(int error_code);
int rdna3_get_last_error(void);

/* Device Properties Query */
int rdna3_device_get_attribute(int device_id, int attribute, int *value);

/* Device attributes */
#define RDNA3_DEVICE_ATTRIBUTE_COMPUTE_UNITS           0
#define RDNA3_DEVICE_ATTRIBUTE_WAVEFRONT_SIZE          1
#define RDNA3_DEVICE_ATTRIBUTE_MAX_WORKGROUP_SIZE      2
#define RDNA3_DEVICE_ATTRIBUTE_MEMORY_SIZE             3
#define RDNA3_DEVICE_ATTRIBUTE_MEMORY_BANDWIDTH        4
#define RDNA3_DEVICE_ATTRIBUTE_CLOCK_RATE              5
#define RDNA3_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT    6

/* Performance Monitoring */
int rdna3_profiler_start(int device_id);
int rdna3_profiler_stop(int device_id);
int rdna3_profiler_get_counters(int device_id, void *counters, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* RDNA3_RUNTIME_H */