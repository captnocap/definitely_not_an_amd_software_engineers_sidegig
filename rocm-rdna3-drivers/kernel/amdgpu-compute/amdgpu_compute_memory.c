/*
 * AMDGPU Compute Memory Management for RDNA3
 * 
 * This handles memory allocation, mapping, and transfers for compute workloads
 * Because your 24GB VRAM deserves proper management!
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/dma-mapping.h>
#include <linux/vmalloc.h>
#include <linux/mm.h>
#include <linux/highmem.h>

#include "../rdna3-hal/rdna3_registers.h"
#include "../../include/rdna3_types.h"

/* Memory allocation flags */
#define RDNA3_MEM_FLAG_VRAM             (1 << 0)
#define RDNA3_MEM_FLAG_GTT              (1 << 1)
#define RDNA3_MEM_FLAG_SYSTEM           (1 << 2)
#define RDNA3_MEM_FLAG_COHERENT         (1 << 3)
#define RDNA3_MEM_FLAG_CACHED           (1 << 4)

/* Memory object structure */
struct rdna3_memory_object {
    struct list_head list;
    uint32_t handle;
    uint32_t flags;
    size_t size;
    size_t alignment;
    
    /* GPU addresses */
    uint64_t gpu_addr;
    uint64_t cpu_addr;
    
    /* Backing storage */
    void *cpu_ptr;
    struct page **pages;
    int num_pages;
    
    /* DMA mapping */
    dma_addr_t dma_addr;
    bool dma_mapped;
    
    /* Reference counting */
    atomic_t ref_count;
    
    /* Memory pool */
    struct rdna3_memory_pool *pool;
};

/* Memory manager context */
struct rdna3_memory_manager {
    struct device *dev;
    void __iomem *mmio_base;
    
    /* Memory pools */
    struct rdna3_memory_pool *vram_pool;
    struct rdna3_memory_pool *gtt_pool;
    struct rdna3_memory_pool *system_pool;
    
    /* Memory objects */
    struct list_head memory_objects;
    spinlock_t object_lock;
    atomic_t handle_counter;
    
    /* Statistics */
    uint64_t total_allocations;
    uint64_t total_bytes_allocated;
    uint64_t peak_bytes_allocated;
    uint64_t current_bytes_allocated;
    
    /* Performance counters */
    uint64_t memory_copies;
    uint64_t bytes_copied;
    uint64_t copy_time_ns;
};

/**
 * rdna3_mem_get_pool - Get appropriate memory pool for flags
 * @mem_mgr: Memory manager
 * @flags: Allocation flags
 * 
 * Returns memory pool or NULL if invalid flags
 */
static struct rdna3_memory_pool *rdna3_mem_get_pool(struct rdna3_memory_manager *mem_mgr,
                                                   uint32_t flags)
{
    if (flags & RDNA3_MEM_FLAG_VRAM) {
        return mem_mgr->vram_pool;
    } else if (flags & RDNA3_MEM_FLAG_GTT) {
        return mem_mgr->gtt_pool;
    } else if (flags & RDNA3_MEM_FLAG_SYSTEM) {
        return mem_mgr->system_pool;
    }
    
    /* Default to VRAM for compute workloads */
    return mem_mgr->vram_pool;
}

/**
 * rdna3_mem_allocate_pages - Allocate system pages for memory object
 * @mem_obj: Memory object
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_mem_allocate_pages(struct rdna3_memory_object *mem_obj)
{
    int i;
    gfp_t gfp_flags = GFP_KERNEL;
    
    if (mem_obj->flags & RDNA3_MEM_FLAG_COHERENT) {
        gfp_flags |= __GFP_DMA32;
    }
    
    mem_obj->num_pages = (mem_obj->size + PAGE_SIZE - 1) >> PAGE_SHIFT;
    mem_obj->pages = kzalloc(mem_obj->num_pages * sizeof(struct page *), GFP_KERNEL);
    if (!mem_obj->pages) {
        return -ENOMEM;
    }
    
    /* Allocate pages */
    for (i = 0; i < mem_obj->num_pages; i++) {
        mem_obj->pages[i] = alloc_page(gfp_flags);
        if (!mem_obj->pages[i]) {
            pr_err("rdna3_mem: Failed to allocate page %d/%d\n", i, mem_obj->num_pages);
            goto cleanup_pages;
        }
    }
    
    /* Create CPU mapping */
    mem_obj->cpu_ptr = vmap(mem_obj->pages, mem_obj->num_pages, VM_MAP, PAGE_KERNEL);
    if (!mem_obj->cpu_ptr) {
        pr_err("rdna3_mem: Failed to create CPU mapping\n");
        goto cleanup_pages;
    }
    
    mem_obj->cpu_addr = (uint64_t)mem_obj->cpu_ptr;
    
    pr_debug("rdna3_mem: Allocated %d pages for memory object\n", mem_obj->num_pages);
    return 0;
    
cleanup_pages:
    for (i = 0; i < mem_obj->num_pages; i++) {
        if (mem_obj->pages[i]) {
            __free_page(mem_obj->pages[i]);
        }
    }
    kfree(mem_obj->pages);
    mem_obj->pages = NULL;
    mem_obj->num_pages = 0;
    return -ENOMEM;
}

/**
 * rdna3_mem_free_pages - Free system pages for memory object
 * @mem_obj: Memory object
 */
static void rdna3_mem_free_pages(struct rdna3_memory_object *mem_obj)
{
    int i;
    
    if (mem_obj->cpu_ptr) {
        vunmap(mem_obj->cpu_ptr);
        mem_obj->cpu_ptr = NULL;
        mem_obj->cpu_addr = 0;
    }
    
    if (mem_obj->pages) {
        for (i = 0; i < mem_obj->num_pages; i++) {
            if (mem_obj->pages[i]) {
                __free_page(mem_obj->pages[i]);
            }
        }
        kfree(mem_obj->pages);
        mem_obj->pages = NULL;
        mem_obj->num_pages = 0;
    }
}

/**
 * rdna3_mem_map_to_gpu - Map memory object to GPU address space
 * @mem_obj: Memory object
 * @mem_mgr: Memory manager
 * 
 * Returns 0 on success, negative error code on failure
 */
static int rdna3_mem_map_to_gpu(struct rdna3_memory_object *mem_obj,
                               struct rdna3_memory_manager *mem_mgr)
{
    struct rdna3_memory_pool *pool = mem_obj->pool;
    unsigned long flags;
    
    if (!pool) {
        return -EINVAL;
    }
    
    spin_lock_irqsave(&pool->lock, flags);
    
    /* Simple allocation - in real implementation, this would use a proper allocator */
    /* For VRAM allocations, we would program the memory controller */
    /* For GTT allocations, we would update the GTT table */
    
    if (mem_obj->flags & RDNA3_MEM_FLAG_VRAM) {
        /* Allocate from VRAM pool */
        mem_obj->gpu_addr = pool->base_address + 
                           (mem_mgr->current_bytes_allocated & (pool->size - 1));
    } else if (mem_obj->flags & RDNA3_MEM_FLAG_GTT) {
        /* Allocate from GTT pool */
        mem_obj->gpu_addr = pool->base_address + 
                           (mem_mgr->current_bytes_allocated & (pool->size - 1));
        
        /* Map pages through GTT */
        if (mem_obj->pages) {
            mem_obj->dma_addr = dma_map_page(mem_mgr->dev, mem_obj->pages[0], 0,
                                           mem_obj->size, DMA_BIDIRECTIONAL);
            if (dma_mapping_error(mem_mgr->dev, mem_obj->dma_addr)) {
                spin_unlock_irqrestore(&pool->lock, flags);
                return -ENOMEM;
            }
            mem_obj->dma_mapped = true;
        }
    } else {
        /* System memory - use DMA mapping */
        if (mem_obj->pages) {
            mem_obj->dma_addr = dma_map_page(mem_mgr->dev, mem_obj->pages[0], 0,
                                           mem_obj->size, DMA_BIDIRECTIONAL);
            if (dma_mapping_error(mem_mgr->dev, mem_obj->dma_addr)) {
                spin_unlock_irqrestore(&pool->lock, flags);
                return -ENOMEM;
            }
            mem_obj->gpu_addr = mem_obj->dma_addr;
            mem_obj->dma_mapped = true;
        }
    }
    
    spin_unlock_irqrestore(&pool->lock, flags);
    
    pr_debug("rdna3_mem: Mapped memory object to GPU address 0x%llx\n", mem_obj->gpu_addr);
    return 0;
}

/**
 * rdna3_mem_unmap_from_gpu - Unmap memory object from GPU address space
 * @mem_obj: Memory object
 * @mem_mgr: Memory manager
 */
static void rdna3_mem_unmap_from_gpu(struct rdna3_memory_object *mem_obj,
                                    struct rdna3_memory_manager *mem_mgr)
{
    if (mem_obj->dma_mapped) {
        dma_unmap_page(mem_mgr->dev, mem_obj->dma_addr, mem_obj->size, 
                      DMA_BIDIRECTIONAL);
        mem_obj->dma_mapped = false;
    }
    
    mem_obj->gpu_addr = 0;
}

/**
 * rdna3_compute_memory_alloc - Allocate memory for compute workloads
 * @mem_mgr: Memory manager
 * @size: Size to allocate in bytes
 * @alignment: Alignment requirement
 * @flags: Allocation flags
 * @handle: Output handle
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_compute_memory_alloc(struct rdna3_memory_manager *mem_mgr,
                              size_t size, size_t alignment, uint32_t flags,
                              uint32_t *handle)
{
    struct rdna3_memory_object *mem_obj;
    struct rdna3_memory_pool *pool;
    unsigned long irq_flags;
    int ret;
    
    if (!mem_mgr || !handle || size == 0) {
        return -EINVAL;
    }
    
    /* Align size to page boundary */
    size = RDNA3_ALIGN(size, PAGE_SIZE);
    if (alignment < PAGE_SIZE) {
        alignment = PAGE_SIZE;
    }
    
    /* Get appropriate memory pool */
    pool = rdna3_mem_get_pool(mem_mgr, flags);
    if (!pool) {
        pr_err("rdna3_mem: Invalid memory flags 0x%x\n", flags);
        return -EINVAL;
    }
    
    /* Allocate memory object */
    mem_obj = kzalloc(sizeof(struct rdna3_memory_object), GFP_KERNEL);
    if (!mem_obj) {
        return -ENOMEM;
    }
    
    /* Initialize memory object */
    mem_obj->handle = atomic_inc_return(&mem_mgr->handle_counter);
    mem_obj->flags = flags;
    mem_obj->size = size;
    mem_obj->alignment = alignment;
    mem_obj->pool = pool;
    atomic_set(&mem_obj->ref_count, 1);
    
    /* Allocate backing storage */
    ret = rdna3_mem_allocate_pages(mem_obj);
    if (ret) {
        pr_err("rdna3_mem: Failed to allocate pages: %d\n", ret);
        kfree(mem_obj);
        return ret;
    }
    
    /* Map to GPU address space */
    ret = rdna3_mem_map_to_gpu(mem_obj, mem_mgr);
    if (ret) {
        pr_err("rdna3_mem: Failed to map to GPU: %d\n", ret);
        rdna3_mem_free_pages(mem_obj);
        kfree(mem_obj);
        return ret;
    }
    
    /* Add to memory object list */
    spin_lock_irqsave(&mem_mgr->object_lock, irq_flags);
    list_add_tail(&mem_obj->list, &mem_mgr->memory_objects);
    
    /* Update statistics */
    mem_mgr->total_allocations++;
    mem_mgr->total_bytes_allocated += size;
    mem_mgr->current_bytes_allocated += size;
    if (mem_mgr->current_bytes_allocated > mem_mgr->peak_bytes_allocated) {
        mem_mgr->peak_bytes_allocated = mem_mgr->current_bytes_allocated;
    }
    
    spin_unlock_irqrestore(&mem_mgr->object_lock, irq_flags);
    
    *handle = mem_obj->handle;
    
    pr_debug("rdna3_mem: Allocated %zu bytes (handle=%u, gpu_addr=0x%llx, cpu_addr=0x%llx)\n",
            size, mem_obj->handle, mem_obj->gpu_addr, mem_obj->cpu_addr);
    
    return 0;
}

/**
 * rdna3_compute_memory_free - Free allocated memory
 * @mem_mgr: Memory manager
 * @handle: Memory handle to free
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_compute_memory_free(struct rdna3_memory_manager *mem_mgr, uint32_t handle)
{
    struct rdna3_memory_object *mem_obj = NULL;
    struct rdna3_memory_object *tmp;
    unsigned long flags;
    bool found = false;
    
    if (!mem_mgr) {
        return -EINVAL;
    }
    
    /* Find memory object */
    spin_lock_irqsave(&mem_mgr->object_lock, flags);
    list_for_each_entry_safe(mem_obj, tmp, &mem_mgr->memory_objects, list) {
        if (mem_obj->handle == handle) {
            list_del(&mem_obj->list);
            found = true;
            break;
        }
    }
    spin_unlock_irqrestore(&mem_mgr->object_lock, flags);
    
    if (!found) {
        pr_err("rdna3_mem: Invalid memory handle %u\n", handle);
        return -EINVAL;
    }
    
    /* Check reference count */
    if (atomic_dec_return(&mem_obj->ref_count) > 0) {
        pr_debug("rdna3_mem: Memory object %u still has references\n", handle);
        return 0;
    }
    
    pr_debug("rdna3_mem: Freeing memory object %u (%zu bytes)\n", handle, mem_obj->size);
    
    /* Update statistics */
    spin_lock_irqsave(&mem_mgr->object_lock, flags);
    mem_mgr->current_bytes_allocated -= mem_obj->size;
    spin_unlock_irqrestore(&mem_mgr->object_lock, flags);
    
    /* Unmap from GPU */
    rdna3_mem_unmap_from_gpu(mem_obj, mem_mgr);
    
    /* Free backing storage */
    rdna3_mem_free_pages(mem_obj);
    
    kfree(mem_obj);
    return 0;
}

/**
 * rdna3_compute_memory_copy - Copy data between memory locations
 * @mem_mgr: Memory manager
 * @dst_handle: Destination memory handle
 * @dst_offset: Offset in destination
 * @src_handle: Source memory handle  
 * @src_offset: Offset in source
 * @size: Number of bytes to copy
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_compute_memory_copy(struct rdna3_memory_manager *mem_mgr,
                             uint32_t dst_handle, size_t dst_offset,
                             uint32_t src_handle, size_t src_offset,
                             size_t size)
{
    struct rdna3_memory_object *dst_obj = NULL, *src_obj = NULL;
    struct rdna3_memory_object *tmp;
    unsigned long flags;
    ktime_t start_time, end_time;
    
    if (!mem_mgr || size == 0) {
        return -EINVAL;
    }
    
    start_time = ktime_get();
    
    /* Find source and destination objects */
    spin_lock_irqsave(&mem_mgr->object_lock, flags);
    list_for_each_entry(tmp, &mem_mgr->memory_objects, list) {
        if (tmp->handle == dst_handle) {
            dst_obj = tmp;
        }
        if (tmp->handle == src_handle) {
            src_obj = tmp;
        }
        if (dst_obj && src_obj) {
            break;
        }
    }
    spin_unlock_irqrestore(&mem_mgr->object_lock, flags);
    
    if (!dst_obj) {
        pr_err("rdna3_mem: Invalid destination handle %u\n", dst_handle);
        return -EINVAL;
    }
    
    if (!src_obj) {
        pr_err("rdna3_mem: Invalid source handle %u\n", src_handle);
        return -EINVAL;
    }
    
    /* Validate offsets and size */
    if (dst_offset + size > dst_obj->size) {
        pr_err("rdna3_mem: Destination copy exceeds buffer size\n");
        return -EINVAL;
    }
    
    if (src_offset + size > src_obj->size) {
        pr_err("rdna3_mem: Source copy exceeds buffer size\n");
        return -EINVAL;
    }
    
    /* Perform copy */
    if (src_obj->cpu_ptr && dst_obj->cpu_ptr) {
        /* CPU-to-CPU copy */
        memcpy((char *)dst_obj->cpu_ptr + dst_offset,
               (char *)src_obj->cpu_ptr + src_offset, size);
    } else {
        /* In a real implementation, this would use DMA or GPU copy engines */
        pr_debug("rdna3_mem: GPU memory copy not yet implemented\n");
        return -ENOSYS;
    }
    
    end_time = ktime_get();
    
    /* Update statistics */
    spin_lock_irqsave(&mem_mgr->object_lock, flags);
    mem_mgr->memory_copies++;
    mem_mgr->bytes_copied += size;
    mem_mgr->copy_time_ns += ktime_to_ns(ktime_sub(end_time, start_time));
    spin_unlock_irqrestore(&mem_mgr->object_lock, flags);
    
    pr_debug("rdna3_mem: Copied %zu bytes from handle %u to handle %u\n",
            size, src_handle, dst_handle);
    
    return 0;
}

/**
 * rdna3_compute_memory_get_info - Get memory object information
 * @mem_mgr: Memory manager
 * @handle: Memory handle
 * @gpu_addr: Output GPU address
 * @cpu_addr: Output CPU address
 * @size: Output size
 * 
 * Returns 0 on success, negative error code on failure
 */
int rdna3_compute_memory_get_info(struct rdna3_memory_manager *mem_mgr,
                                 uint32_t handle, uint64_t *gpu_addr,
                                 uint64_t *cpu_addr, size_t *size)
{
    struct rdna3_memory_object *mem_obj = NULL;
    struct rdna3_memory_object *tmp;
    unsigned long flags;
    bool found = false;
    
    if (!mem_mgr) {
        return -EINVAL;
    }
    
    /* Find memory object */
    spin_lock_irqsave(&mem_mgr->object_lock, flags);
    list_for_each_entry(tmp, &mem_mgr->memory_objects, list) {
        if (tmp->handle == handle) {
            mem_obj = tmp;
            found = true;
            break;
        }
    }
    spin_unlock_irqrestore(&mem_mgr->object_lock, flags);
    
    if (!found) {
        return -EINVAL;
    }
    
    if (gpu_addr) *gpu_addr = mem_obj->gpu_addr;
    if (cpu_addr) *cpu_addr = mem_obj->cpu_addr;
    if (size) *size = mem_obj->size;
    
    return 0;
}

EXPORT_SYMBOL(rdna3_compute_memory_alloc);
EXPORT_SYMBOL(rdna3_compute_memory_free);
EXPORT_SYMBOL(rdna3_compute_memory_copy);
EXPORT_SYMBOL(rdna3_compute_memory_get_info);