#ifndef RDNA3_MIOPEN_COMMON_H
#define RDNA3_MIOPEN_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include "../../include/rdna3_types.h"

/* Activation function types */
typedef enum {
    RDNA3_ACTIVATION_RELU = 0,
    RDNA3_ACTIVATION_SIGMOID = 1,
    RDNA3_ACTIVATION_TANH = 2,
    RDNA3_ACTIVATION_GELU = 3,
    RDNA3_ACTIVATION_SWISH = 4,
    RDNA3_ACTIVATION_LEAKY_RELU = 5,
    RDNA3_ACTIVATION_ELU = 6
} rdna3_activation_type_t;

/* Pooling types */
typedef enum {
    RDNA3_POOLING_MAX = 0,
    RDNA3_POOLING_AVERAGE = 1,
    RDNA3_POOLING_GLOBAL_MAX = 2,
    RDNA3_POOLING_GLOBAL_AVERAGE = 3
} rdna3_pooling_type_t;

/* Normalization types */
typedef enum {
    RDNA3_NORM_BATCH = 0,
    RDNA3_NORM_LAYER = 1,
    RDNA3_NORM_INSTANCE = 2,
    RDNA3_NORM_GROUP = 3
} rdna3_norm_type_t;

/* Tensor descriptor */
struct rdna3_tensor_descriptor {
    int ndim;
    int dims[8];        /* Up to 8 dimensions */
    int strides[8];     /* Strides for each dimension */
    size_t total_size;  /* Total size in elements */
    int data_type;      /* 0=FP32, 1=FP16, 2=INT8 */
};

/* Convolution descriptor */
struct rdna3_conv_descriptor {
    int pad_h, pad_w;
    int stride_h, stride_w;
    int dilation_h, dilation_w;
    int groups;
    bool use_bias;
    rdna3_activation_type_t fused_activation;
};

/* MIOpen context */
struct rdna3_miopen_context {
    int device_id;
    void *device_context;
    void *stream;
    
    /* Workspace management */
    void *workspace_buffer;
    size_t workspace_size;
    
    /* Performance tracking */
    uint64_t total_conv_ops;
    uint64_t total_activation_ops;
    uint64_t total_pooling_ops;
    uint64_t total_norm_ops;
    double total_execution_time_ms;
    
    /* Configuration */
    bool enable_mixed_precision;
    bool enable_tensor_cores;  /* For future RDNA4+ */
    bool enable_auto_tuning;
    int preferred_algorithm;
};

/* Function prototypes */

/* Context management */
int rdna3_miopen_create_context(int device_id, struct rdna3_miopen_context **context);
int rdna3_miopen_destroy_context(struct rdna3_miopen_context *context);
int rdna3_miopen_set_stream(struct rdna3_miopen_context *context, void *stream);

/* Tensor operations */
int rdna3_create_tensor_descriptor(struct rdna3_tensor_descriptor *desc,
                                  int ndim, const int *dims, int data_type);
void rdna3_destroy_tensor_descriptor(struct rdna3_tensor_descriptor *desc);

/* Convolution operations */
int rdna3_conv2d_forward(const float *input, const float *weight, float *output,
                        int batch_size, int in_channels, int out_channels,
                        int input_h, int input_w, int kernel_h, int kernel_w,
                        int stride_h, int stride_w, int pad_h, int pad_w);

int rdna3_conv2d_backward_data(const float *grad_output, const float *weight, float *grad_input,
                              int batch_size, int in_channels, int out_channels,
                              int input_h, int input_w, int kernel_h, int kernel_w,
                              int stride_h, int stride_w, int pad_h, int pad_w);

int rdna3_conv2d_backward_weight(const float *input, const float *grad_output, float *grad_weight,
                                int batch_size, int in_channels, int out_channels,
                                int input_h, int input_w, int kernel_h, int kernel_w,
                                int stride_h, int stride_w, int pad_h, int pad_w);

/* Activation functions */
int rdna3_activation_forward(const float *input, float *output, int size, 
                           rdna3_activation_type_t activation_type);
int rdna3_activation_backward(const float *grad_output, const float *input, float *grad_input,
                            int size, rdna3_activation_type_t activation_type);

/* Pooling operations */
int rdna3_pooling2d_forward(const float *input, float *output,
                           int batch_size, int channels, int input_h, int input_w,
                           int kernel_h, int kernel_w, int stride_h, int stride_w,
                           int pad_h, int pad_w, rdna3_pooling_type_t pooling_type);

/* Normalization operations */
int rdna3_batch_norm_forward(const float *input, float *output,
                           const float *scale, const float *bias,
                           const float *running_mean, const float *running_var,
                           int batch_size, int channels, int height, int width,
                           float eps);

int rdna3_layer_norm_forward(const float *input, float *output,
                           const float *scale, const float *bias,
                           int batch_size, int seq_len, int hidden_size,
                           float eps);

/* Attention operations (for transformers) */
int rdna3_multi_head_attention_forward(const float *query, const float *key, const float *value,
                                     float *output, int batch_size, int seq_len,
                                     int num_heads, int head_dim, float scale);

/* Utility functions */
void rdna3_miopen_benchmark_convolutions(void);
int rdna3_miopen_validate_operations(void);
void rdna3_miopen_print_performance_stats(const struct rdna3_miopen_context *context);

/* Auto-tuning */
int rdna3_miopen_auto_tune_conv2d(int batch_size, int in_channels, int out_channels,
                                 int input_h, int input_w, int kernel_h, int kernel_w);

/* Memory management */
int rdna3_miopen_allocate_workspace(struct rdna3_miopen_context *context, size_t size);
void rdna3_miopen_free_workspace(struct rdna3_miopen_context *context);

#endif /* RDNA3_MIOPEN_COMMON_H */