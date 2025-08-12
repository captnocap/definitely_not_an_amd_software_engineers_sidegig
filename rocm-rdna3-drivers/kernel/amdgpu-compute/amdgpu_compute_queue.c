/*
 * AMDGPU Compute Queue Management for RDNA3
 * 
 * This handles compute queue creation, management, and job submission
 * Because your 7900 XTX deserves proper compute queue support!
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/workqueue.h>
#include <linux/completion.h>
#include <linux/kthread.h>

#include "../rdna3-hal/rdna3_registers.h"
#include "../../include/rdna3_types.h"

/* Queue states */
#define RDNA3_QUEUE_STATE_IDLE          0
#define RDNA3_QUEUE_STATE_ACTIVE        1
#define RDNA3_QUEUE_STATE_SUSPENDED     2
#define RDNA3_QUEUE_STATE_ERROR         3

/* Job states */
#define RDNA3_JOB_STATE_PENDING         0
#define RDNA3_JOB_STATE_RUNNING         1
#define RDNA3_JOB_STATE_COMPLETED       2
#define RDNA3_JOB_STATE_ERROR           3

/* Compute job structure */
struct rdna3_compute_job {
    struct list_head list;
    uint32_t job_id;
    uint32_t state;
    
    /* Job parameters */
    uint32_t grid_dim_x, grid_dim_y, grid_dim_z;
    uint32_t block_dim_x, block_dim_y, block_dim_z;
    uint32_t shared_memory_size;
    
    /* Kernel and arguments */
    void *kernel_code;
    size_t kernel_size;
    void **args;
    size_t *arg_sizes;
    int num_args;
    
    /* Synchronization */
    struct completion completion;
    
    /* Timing */
    ktime_t submit_time;
    ktime_t start_time;
    ktime_t end_time;
    
    /* Error handling */
    int error_code;
    char error_message[256];
};

/* Queue management context */
struct rdna3_queue_manager {
    void __iomem *mmio_base;
    struct device *dev;
    
    /* Queue configuration */
    uint32_t max_queues;
    uint32_t active_queues;
    struct rdna3_compute_queue **queues;
    
    /* Job scheduling */
    struct workqueue_struct *scheduler_wq;
    struct work_struct scheduler_work;
    
    /* Statistics */
    uint64_t total_jobs_submitted;
    uint64_t total_jobs_completed;
    uint64_t total_execution_time_ns;
    
    /* Synchronization */
    spinlock_t queue_lock;
    struct mutex job_lock;
};

/**
 * rdna3_queue_read_reg32 - Read queue-related register
 */
static uint32_t rdna3_queue_read_reg32(struct rdna3_compute_queue *queue, uint32_t offset)
{
    if (!queue || !queue->mmio_base) {
        return 0xFFFFFFFF;
    }
    
    return ioread32(queue->mmio_base + offset);
}

/**
 * rdna3_queue_write_reg32 - Write queue-related register
 */
static void rdna3_queue_write_reg32(struct rdna3_compute_queue *queue, 
                                   uint32_t offset, uint32_t value)
{
    if (!queue || !queue->mmio_base) {
        return;
    }
    
    iowrite32(value, queue->mmio_base + offset);
}

/**
 * rdna3_queue_configure_hqd - Configure Hardware Queue Descriptor
 * @queue: Compute queue
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_queue_configure_hqd(struct rdna3_compute_queue *queue)
{
    uint32_t hqd_base_reg = RDNA3_REG_CP_HQD_ACTIVE + (queue->queue_id * 0x100);
    
    pr_debug("rdna3_queue: Configuring HQD for queue %u\n", queue->queue_id);
    
    /* Deactivate queue first */
    rdna3_queue_write_reg32(queue, hqd_base_reg, 0);
    
    /* Configure queue parameters */
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x04, 0);  /* VMID */
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x0C, queue->priority);  /* Priority */
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x14, 0x1000);  /* Quantum */
    
    /* Set up packet queue base address */
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x18, 
                           lower_32_bits(queue->pq_base_addr));
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x1C, 
                           upper_32_bits(queue->pq_base_addr));
    
    /* Configure doorbell */
    rdna3_queue_write_reg32(queue, hqd_base_reg + 0x2C, 
                           (uint32_t)queue->doorbell_offset);
    
    /* Activate queue */
    rdna3_queue_write_reg32(queue, hqd_base_reg, RDNA3_CP_HQD_ACTIVE_ACTIVE);
    
    pr_debug("rdna3_queue: HQD configured for queue %u\n", queue->queue_id);
    return 0;
}

/**
 * rdna3_queue_allocate_resources - Allocate queue resources
 * @queue: Compute queue
 * @queue_size: Size of packet queue in bytes
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_queue_allocate_resources(struct rdna3_compute_queue *queue, size_t queue_size)
{
    /* Allocate packet queue memory */
    queue->pq_buffer = dma_alloc_coherent(queue->device, queue_size,
                                         &queue->pq_base_addr, GFP_KERNEL);
    if (!queue->pq_buffer) {
        pr_err("rdna3_queue: Failed to allocate packet queue buffer\n");
        return -ENOMEM;
    }
    
    queue->pq_size = queue_size;
    queue->wptr = 0;
    queue->rptr = 0;
    
    /* Clear packet queue */
    memset(queue->pq_buffer, 0, queue_size);
    
    pr_debug("rdna3_queue: Allocated %zu bytes for packet queue\n", queue_size);
    return 0;
}

/**
 * rdna3_queue_free_resources - Free queue resources
 * @queue: Compute queue
 */
static void rdna3_queue_free_resources(struct rdna3_compute_queue *queue)
{
    if (queue->pq_buffer) {
        dma_free_coherent(queue->device, queue->pq_size,
                         queue->pq_buffer, queue->pq_base_addr);
        queue->pq_buffer = NULL;
        queue->pq_base_addr = 0;
        queue->pq_size = 0;
    }
}

/**
 * rdna3_job_scheduler_work - Job scheduler work function
 * @work: Work structure
 */
static void rdna3_job_scheduler_work(struct work_struct *work)
{
    struct rdna3_queue_manager *qmgr = container_of(work, struct rdna3_queue_manager, 
                                                   scheduler_work);
    struct rdna3_compute_job *job, *tmp;
    int i;
    
    /* Process pending jobs on all queues */
    for (i = 0; i < qmgr->active_queues; i++) {
        struct rdna3_compute_queue *queue = qmgr->queues[i];
        if (!queue) continue;
        
        mutex_lock(&qmgr->job_lock);
        
        list_for_each_entry_safe(job, tmp, &queue->pending_jobs, list) {
            if (job->state != RDNA3_JOB_STATE_PENDING) {
                continue;
            }
            
            /* Simulate job execution */
            job->state = RDNA3_JOB_STATE_RUNNING;
            job->start_time = ktime_get();
            
            pr_debug("rdna3_queue: Starting job %u on queue %u\n", 
                    job->job_id, queue->queue_id);
            
            /* In a real implementation, this would submit the job to hardware */
            /* For now, simulate execution time */
            msleep(1);  /* Simulate 1ms execution */
            
            job->end_time = ktime_get();
            job->state = RDNA3_JOB_STATE_COMPLETED;
            
            /* Update statistics */
            queue->jobs_completed++;
            queue->total_execution_time += ktime_to_ns(ktime_sub(job->end_time, job->start_time));
            qmgr->total_jobs_completed++;
            qmgr->total_execution_time_ns += ktime_to_ns(ktime_sub(job->end_time, job->start_time));
            
            /* Signal completion */
            complete(&job->completion);
            
            pr_debug("rdna3_queue: Completed job %u on queue %u\n", 
                    job->job_id, queue->queue_id);
        }
        
        mutex_unlock(&qmgr->job_lock);
    }
}

/**
 * rdna3_compute_queue_create - Create a compute queue
 * @device: Device context
 * @priority: Queue priority (0-7, higher = more priority)
 * @queue_size: Size of packet queue in bytes
 * 
 * Returns queue pointer on success, NULL on failure
 */
struct rdna3_compute_queue *rdna3_compute_queue_create(struct device *device,
                                                      void __iomem *mmio_base,
                                                      uint32_t queue_id,
                                                      uint32_t priority,
                                                      size_t queue_size)
{
    struct rdna3_compute_queue *queue;
    int ret;
    
    if (!device || !mmio_base) {
        return NULL;
    }
    
    queue = kzalloc(sizeof(struct rdna3_compute_queue), GFP_KERNEL);
    if (!queue) {
        return NULL;
    }
    
    /* Initialize queue structure */
    queue->device = device;
    queue->mmio_base = mmio_base;
    queue->queue_id = queue_id;
    queue->priority = priority;
    queue->state = RDNA3_QUEUE_STATE_IDLE;
    
    /* Initialize job list */
    INIT_LIST_HEAD(&queue->pending_jobs);
    spin_lock_init(&queue->job_lock);
    
    /* Allocate queue resources */
    ret = rdna3_queue_allocate_resources(queue, queue_size);
    if (ret) {
        pr_err("rdna3_queue: Failed to allocate queue resources: %d\n", ret);
        kfree(queue);
        return NULL;
    }
    
    /* Configure hardware queue descriptor */
    ret = rdna3_queue_configure_hqd(queue);
    if (ret) {
        pr_err("rdna3_queue: Failed to configure HQD: %d\n", ret);
        rdna3_queue_free_resources(queue);
        kfree(queue);
        return NULL;
    }
    
    queue->state = RDNA3_QUEUE_STATE_ACTIVE;
    
    pr_info("rdna3_queue: Created compute queue %u (priority=%u, size=%zu)\n",
            queue_id, priority, queue_size);
    
    return queue;
}

/**
 * rdna3_compute_queue_destroy - Destroy a compute queue
 * @queue: Queue to destroy
 */
void rdna3_compute_queue_destroy(struct rdna3_compute_queue *queue)
{
    struct rdna3_compute_job *job, *tmp;
    
    if (!queue) {
        return;
    }
    
    pr_info("rdna3_queue: Destroying compute queue %u\n", queue->queue_id);
    
    /* Deactivate queue */
    queue->state = RDNA3_QUEUE_STATE_SUSPENDED;
    rdna3_queue_write_reg32(queue, RDNA3_REG_CP_HQD_ACTIVE + (queue->queue_id * 0x100), 0);
    
    /* Clean up pending jobs */
    list_for_each_entry_safe(job, tmp, &queue->pending_jobs, list) {
        list_del(&job->list);
        complete(&job->completion);  /* Wake up any waiters */
        kfree(job->args);
        kfree(job->arg_sizes);
        kfree(job);
    }
    
    /* Free resources */
    rdna3_queue_free_resources(queue);
    
    pr_info("rdna3_queue: Queue %u destroyed (completed %llu jobs)\n",
            queue->queue_id, queue->jobs_completed);
    
    kfree(queue);
}

/**
 * rdna3_compute_queue_submit_job - Submit a compute job to queue
 * @queue: Target queue
 * @job_params: Job parameters
 * @kernel_code: Kernel code buffer
 * @kernel_size: Size of kernel code
 * @args: Kernel arguments
 * @arg_sizes: Sizes of kernel arguments
 * @num_args: Number of arguments
 * 
 * Returns job ID on success, negative error code on failure
 */
int rdna3_compute_queue_submit_job(struct rdna3_compute_queue *queue,
                                  struct rdna3_kernel_launch_params *job_params,
                                  void *kernel_code, size_t kernel_size,
                                  void **args, size_t *arg_sizes, int num_args)
{
    struct rdna3_compute_job *job;
    static atomic_t job_id_counter = ATOMIC_INIT(1);
    
    if (!queue || !job_params || !kernel_code) {
        return -EINVAL;
    }
    
    if (queue->state != RDNA3_QUEUE_STATE_ACTIVE) {
        pr_err("rdna3_queue: Queue %u is not active\n", queue->queue_id);
        return -ENODEV;
    }
    
    /* Allocate job structure */
    job = kzalloc(sizeof(struct rdna3_compute_job), GFP_KERNEL);
    if (!job) {
        return -ENOMEM;
    }
    
    /* Initialize job */
    job->job_id = atomic_inc_return(&job_id_counter);
    job->state = RDNA3_JOB_STATE_PENDING;
    job->grid_dim_x = job_params->grid_dim_x;
    job->grid_dim_y = job_params->grid_dim_y;
    job->grid_dim_z = job_params->grid_dim_z;
    job->block_dim_x = job_params->block_dim_x;
    job->block_dim_y = job_params->block_dim_y;
    job->block_dim_z = job_params->block_dim_z;
    job->shared_memory_size = job_params->shared_memory_size;
    job->kernel_code = kernel_code;
    job->kernel_size = kernel_size;
    job->args = args;
    job->arg_sizes = arg_sizes;
    job->num_args = num_args;
    job->submit_time = ktime_get();
    
    init_completion(&job->completion);
    
    /* Add to queue */
    spin_lock(&queue->job_lock);
    list_add_tail(&job->list, &queue->pending_jobs);
    queue->jobs_submitted++;
    spin_unlock(&queue->job_lock);
    
    pr_debug("rdna3_queue: Submitted job %u to queue %u (grid=%ux%ux%u, block=%ux%ux%u)\n",
            job->job_id, queue->queue_id,
            job->grid_dim_x, job->grid_dim_y, job->grid_dim_z,
            job->block_dim_x, job->block_dim_y, job->block_dim_z);
    
    return job->job_id;
}

/**
 * rdna3_compute_queue_wait_job - Wait for job completion
 * @queue: Queue containing the job
 * @job_id: Job ID to wait for
 * @timeout_ms: Timeout in milliseconds (0 = no timeout)
 * 
 * Returns 0 on success, negative error code on failure/timeout
 */
int rdna3_compute_queue_wait_job(struct rdna3_compute_queue *queue, 
                                uint32_t job_id, uint32_t timeout_ms)
{
    struct rdna3_compute_job *job = NULL;
    struct rdna3_compute_job *tmp;
    int ret = 0;
    
    if (!queue) {
        return -EINVAL;
    }
    
    /* Find the job */
    spin_lock(&queue->job_lock);
    list_for_each_entry(tmp, &queue->pending_jobs, list) {
        if (tmp->job_id == job_id) {
            job = tmp;
            break;
        }
    }
    spin_unlock(&queue->job_lock);
    
    if (!job) {
        pr_err("rdna3_queue: Job %u not found in queue %u\n", job_id, queue->queue_id);
        return -ENOENT;
    }
    
    /* Wait for completion */
    if (timeout_ms == 0) {
        wait_for_completion(&job->completion);
    } else {
        ret = wait_for_completion_timeout(&job->completion, 
                                         msecs_to_jiffies(timeout_ms));
        if (ret == 0) {
            pr_err("rdna3_queue: Job %u timed out after %u ms\n", job_id, timeout_ms);
            return -ETIMEDOUT;
        }
    }
    
    /* Check job result */
    if (job->state == RDNA3_JOB_STATE_ERROR) {
        pr_err("rdna3_queue: Job %u failed: %s\n", job_id, job->error_message);
        return job->error_code;
    }
    
    pr_debug("rdna3_queue: Job %u completed successfully\n", job_id);
    return 0;
}

EXPORT_SYMBOL(rdna3_compute_queue_create);
EXPORT_SYMBOL(rdna3_compute_queue_destroy);
EXPORT_SYMBOL(rdna3_compute_queue_submit_job);
EXPORT_SYMBOL(rdna3_compute_queue_wait_job);