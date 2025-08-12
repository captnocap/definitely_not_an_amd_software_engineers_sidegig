#ifndef RDNA3_BLAS_COMMON_H
#define RDNA3_BLAS_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include "../../include/rdna3_types.h"

/* BLAS operation types */
typedef enum {
    RDNA3_BLAS_OP_N = 0,  /* No transpose */
    RDNA3_BLAS_OP_T = 1,  /* Transpose */
    RDNA3_BLAS_OP_C = 2   /* Conjugate transpose */
} rdna3_blas_operation_t;

/* BLAS data types */
typedef enum {
    RDNA3_BLAS_TYPE_FP32 = 0,
    RDNA3_BLAS_TYPE_FP64 = 1,
    RDNA3_BLAS_TYPE_FP16 = 2,
    RDNA3_BLAS_TYPE_INT8 = 3,
    RDNA3_BLAS_TYPE_INT32 = 4
} rdna3_blas_datatype_t;

/* Performance counters */
struct rdna3_blas_perf_counters {
    uint64_t total_operations;
    uint64_t total_execution_time_ns;
    uint64_t memory_transfers;
    uint64_t cache_hits;
    uint64_t cache_misses;
    double peak_gflops_achieved;
    double average_gflops;
};

/* BLAS context */
struct rdna3_blas_context {
    int device_id;
    void *device_context;
    void *stream;
    
    /* Performance tracking */
    struct rdna3_blas_perf_counters perf_counters;
    
    /* Configuration */
    bool enable_profiling;
    bool enable_auto_tuning;
    int preferred_workgroup_size;
    
    /* Memory management */
    void *workspace_buffer;
    size_t workspace_size;
};

/* Function prototypes */

/* Context management */
int rdna3_blas_create_context(int device_id, struct rdna3_blas_context **context);
int rdna3_blas_destroy_context(struct rdna3_blas_context *context);
int rdna3_blas_set_stream(struct rdna3_blas_context *context, void *stream);

/* GEMM kernels */
int rdna3_sgemm_kernel_launcher(char transa, char transb,
                               int m, int n, int k,
                               float alpha,
                               const float *a, int lda,
                               const float *b, int ldb,
                               float beta,
                               float *c, int ldc);

int rdna3_dgemm_kernel_launcher(char transa, char transb,
                               int m, int n, int k,
                               double alpha,
                               const double *a, int lda,
                               const double *b, int ldb,
                               double beta,
                               double *c, int ldc);

int rdna3_hgemm_kernel_launcher(char transa, char transb,
                               int m, int n, int k,
                               float alpha,
                               const void *a, int lda,
                               const void *b, int ldb,
                               float beta,
                               void *c, int ldc);

/* BLAS Level 1 operations */
int rdna3_saxpy(int n, float alpha, const float *x, int incx, float *y, int incy);
int rdna3_sdot(int n, const float *x, int incx, const float *y, int incy, float *result);
int rdna3_snrm2(int n, const float *x, int incx, float *result);

/* BLAS Level 2 operations */
int rdna3_sgemv(char trans, int m, int n, float alpha,
               const float *a, int lda, const float *x, int incx,
               float beta, float *y, int incy);

/* Utility functions */
void rdna3_gemm_benchmark(void);
int rdna3_gemm_validate(void);
void rdna3_blas_print_perf_counters(const struct rdna3_blas_perf_counters *counters);

/* Auto-tuning */
int rdna3_blas_auto_tune_gemm(int m, int n, int k, rdna3_blas_datatype_t dtype);

/* Memory utilities */
int rdna3_blas_allocate_workspace(struct rdna3_blas_context *context, size_t size);
void rdna3_blas_free_workspace(struct rdna3_blas_context *context);

#endif /* RDNA3_BLAS_COMMON_H */