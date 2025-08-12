#ifndef RDNA3_REGISTERS_H
#define RDNA3_REGISTERS_H

/*
 * RDNA3 Register Definitions
 * 
 * Based on public AMDGPU documentation and reverse engineering
 * Because apparently AMD thinks consumers don't deserve register docs
 */

/* Graphics Command Processor (GCP) Registers */
#define RDNA3_REG_CP_RB_CNTL                    0x8000
#define RDNA3_REG_CP_RB_BASE                    0x8004
#define RDNA3_REG_CP_RB_BASE_HI                 0x8008
#define RDNA3_REG_CP_RB_RPTR                    0x800C
#define RDNA3_REG_CP_RB_WPTR                    0x8010
#define RDNA3_REG_CP_RB_WPTR_POLL_CNTL          0x8014

/* Compute Command Processor (CPC) Registers */
#define RDNA3_REG_CP_CPC_STATUS                 0x8200
#define RDNA3_REG_CP_CPC_IC_BASE_LO             0x8210
#define RDNA3_REG_CP_CPC_IC_BASE_HI             0x8214
#define RDNA3_REG_CP_CPC_IC_BASE_CNTL           0x8218
#define RDNA3_REG_CP_MEC_CNTL                   0x8234
#define RDNA3_REG_CP_MEC_ME1_UCODE_ADDR         0x8238
#define RDNA3_REG_CP_MEC_ME1_UCODE_DATA         0x823C

/* Hardware Queue Descriptor (HQD) Registers */
#define RDNA3_REG_CP_HQD_ACTIVE                 0x8300
#define RDNA3_REG_CP_HQD_VMID                   0x8304
#define RDNA3_REG_CP_HQD_PERSISTENT_STATE       0x8308
#define RDNA3_REG_CP_HQD_PIPE_PRIORITY          0x830C
#define RDNA3_REG_CP_HQD_QUEUE_PRIORITY         0x8310
#define RDNA3_REG_CP_HQD_QUANTUM                0x8314
#define RDNA3_REG_CP_HQD_PQ_BASE                0x8318
#define RDNA3_REG_CP_HQD_PQ_BASE_HI             0x831C
#define RDNA3_REG_CP_HQD_PQ_RPTR                0x8320
#define RDNA3_REG_CP_HQD_PQ_WPTR_POLL_ADDR      0x8324
#define RDNA3_REG_CP_HQD_PQ_WPTR_POLL_ADDR_HI   0x8328
#define RDNA3_REG_CP_HQD_PQ_DOORBELL_CONTROL    0x832C

/* Shader Engine (SE) Registers */
#define RDNA3_REG_GRBM_GFX_INDEX                0x802C
#define RDNA3_REG_GRBM_STATUS                   0x8010
#define RDNA3_REG_GRBM_STATUS2                  0x8014
#define RDNA3_REG_GRBM_STATUS_SE0               0x8018
#define RDNA3_REG_GRBM_STATUS_SE1               0x801C
#define RDNA3_REG_GRBM_STATUS_SE2               0x8020
#define RDNA3_REG_GRBM_STATUS_SE3               0x8024

/* Compute Unit (CU) Configuration */
#define RDNA3_REG_SH_MEM_CONFIG                 0x8C34
#define RDNA3_REG_SH_MEM_APE1_BASE              0x8C28
#define RDNA3_REG_SH_MEM_APE1_LIMIT             0x8C2C
#define RDNA3_REG_SH_MEM_BASES                  0x8C28

/* Memory Controller (MC) Registers */
#define RDNA3_REG_MC_ARB_RAMCFG                 0x9070
#define RDNA3_REG_MC_ARB_DRAM_TIMING            0x9074
#define RDNA3_REG_MC_ARB_DRAM_TIMING2           0x9078
#define RDNA3_REG_MC_SEQ_MISC0                  0x907C
#define RDNA3_REG_MC_SEQ_MISC1                  0x9080
#define RDNA3_REG_MC_SEQ_MISC3                  0x9084
#define RDNA3_REG_MC_SEQ_MISC5                  0x9088
#define RDNA3_REG_MC_SEQ_MISC7                  0x908C

/* Graphics Block (GB) Configuration */
#define RDNA3_REG_GB_ADDR_CONFIG                0x98F8
#define RDNA3_REG_GB_TILE_MODE0                 0x9900
#define RDNA3_REG_GB_TILE_MODE1                 0x9904
#define RDNA3_REG_GB_TILE_MODE2                 0x9908
#define RDNA3_REG_GB_TILE_MODE3                 0x990C
#define RDNA3_REG_GB_MACROTILE_MODE0            0x9990
#define RDNA3_REG_GB_MACROTILE_MODE1            0x9994

/* Render Backend (RB) Configuration */
#define RDNA3_REG_CC_RB_BACKEND_DISABLE         0x98F4
#define RDNA3_REG_GC_USER_RB_BACKEND_DISABLE    0x98F0
#define RDNA3_REG_PA_SC_RASTER_CONFIG           0x98B0
#define RDNA3_REG_PA_SC_RASTER_CONFIG_1         0x98B4

/* Power and Clock Management */
#define RDNA3_REG_CLK_PWRMGT_CNTL               0x8120
#define RDNA3_REG_DYN_CLK_PINSTRAPS             0x8124
#define RDNA3_REG_GENERAL_PWRMGT                0x8128
#define RDNA3_REG_CG_THERMAL_CTRL               0x812C
#define RDNA3_REG_CG_THERMAL_STATUS             0x8130

/* Interrupt Management */
#define RDNA3_REG_CP_INT_CNTL                   0x8140
#define RDNA3_REG_CP_INT_STATUS                 0x8144
#define RDNA3_REG_CP_INT_ACK                    0x8148

/* RDNA3-Specific Compute Registers */
#define RDNA3_REG_COMPUTE_DISPATCH_INITIATOR    0x8400
#define RDNA3_REG_COMPUTE_DIM_X                 0x8404
#define RDNA3_REG_COMPUTE_DIM_Y                 0x8408
#define RDNA3_REG_COMPUTE_DIM_Z                 0x840C
#define RDNA3_REG_COMPUTE_START_X               0x8410
#define RDNA3_REG_COMPUTE_START_Y               0x8414
#define RDNA3_REG_COMPUTE_START_Z               0x8418
#define RDNA3_REG_COMPUTE_NUM_THREAD_X          0x841C
#define RDNA3_REG_COMPUTE_NUM_THREAD_Y          0x8420
#define RDNA3_REG_COMPUTE_NUM_THREAD_Z          0x8424

/* Wavefront and SIMD Configuration */
#define RDNA3_REG_SPI_CONFIG_CNTL               0x8500
#define RDNA3_REG_SPI_CONFIG_CNTL_1             0x8504
#define RDNA3_REG_SPI_RESOURCE_RESERVE_CU_0     0x8508
#define RDNA3_REG_SPI_RESOURCE_RESERVE_CU_1     0x850C
#define RDNA3_REG_SPI_RESOURCE_RESERVE_EN_CU_0  0x8510
#define RDNA3_REG_SPI_RESOURCE_RESERVE_EN_CU_1  0x8514

/* Cache and Memory Hierarchy */
#define RDNA3_REG_TCP_CHAN_STEER_LO             0x8600
#define RDNA3_REG_TCP_CHAN_STEER_HI             0x8604
#define RDNA3_REG_TCP_INVALIDATE_BASE           0x8608
#define RDNA3_REG_TCP_STATUS                    0x860C

/* Register Field Definitions */

/* CP_MEC_CNTL fields */
#define RDNA3_CP_MEC_CNTL_MEC_ME1_HALT          (1 << 0)
#define RDNA3_CP_MEC_CNTL_MEC_ME2_HALT          (1 << 1)
#define RDNA3_CP_MEC_CNTL_MEC_INVALIDATE_ICACHE (1 << 2)

/* CP_HQD_ACTIVE fields */
#define RDNA3_CP_HQD_ACTIVE_ACTIVE              (1 << 0)

/* GRBM_STATUS fields */
#define RDNA3_GRBM_STATUS_ME_BUSY               (1 << 5)
#define RDNA3_GRBM_STATUS_CP_BUSY               (1 << 29)
#define RDNA3_GRBM_STATUS_CP_COHERENCY_BUSY     (1 << 28)
#define RDNA3_GRBM_STATUS_GUI_ACTIVE            (1 << 31)

/* SH_MEM_CONFIG fields */
#define RDNA3_SH_MEM_CONFIG_DATA_SEL_SHIFT      0
#define RDNA3_SH_MEM_CONFIG_INST_SEL_SHIFT      2
#define RDNA3_SH_MEM_CONFIG_ENABLE_SHIFT        4

/* GB_ADDR_CONFIG fields */
#define RDNA3_GB_ADDR_CONFIG_NUM_PIPES_SHIFT    1
#define RDNA3_GB_ADDR_CONFIG_PIPE_INTERLEAVE_SIZE_SHIFT 4
#define RDNA3_GB_ADDR_CONFIG_NUM_BANKS_SHIFT    12
#define RDNA3_GB_ADDR_CONFIG_NUM_SHADER_ENGINES_SHIFT 13

/* Useful macros for register manipulation */
#define RDNA3_REG_FIELD_MASK(reg, field) \
    (((1 << RDNA3_##reg##_##field##_WIDTH) - 1) << RDNA3_##reg##_##field##_SHIFT)

#define RDNA3_REG_FIELD_GET(value, reg, field) \
    (((value) >> RDNA3_##reg##_##field##_SHIFT) & ((1 << RDNA3_##reg##_##field##_WIDTH) - 1))

#define RDNA3_REG_FIELD_SET(value, reg, field, new_value) \
    (((value) & ~RDNA3_REG_FIELD_MASK(reg, field)) | \
     (((new_value) & ((1 << RDNA3_##reg##_##field##_WIDTH) - 1)) << RDNA3_##reg##_##field##_SHIFT))

/* Register access safety checks */
#define RDNA3_REG_VALID_RANGE(offset) \
    (((offset) >= 0x8000 && (offset) <= 0x8FFF) || \
     ((offset) >= 0x9000 && (offset) <= 0x9FFF))

#endif /* RDNA3_REGISTERS_H */