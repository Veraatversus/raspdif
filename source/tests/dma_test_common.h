#ifndef DMA_TEST_COMMON_H
#define DMA_TEST_COMMON_H

#include <stdbool.h>
#include <stdint.h>
#include "bcm283x_dma.h"
#include "memory.h"

#define TEST_BUFFER_SIZE 4096
#define TEST_PATTERN_COUNT 256

// DMA-Transfer-Breiten
typedef enum {
    DMA_WIDTH_8BIT = 0,
    DMA_WIDTH_16BIT = 1,
    DMA_WIDTH_32BIT = 2
} dma_width_t;

// Test structure to hold DMA buffers and control blocks
typedef struct {
    memory_physical_t src_buf;
    memory_physical_t dst_buf;
    memory_physical_t cb_buf;
    void* src_virt;
    void* dst_virt;
    dma_control_block_t* cb_virt;
} dma_test_buffers_t;

// Gemeinsame Testfunktionen
bool setup_test_buffers(dma_test_buffers_t* bufs);
void cleanup_test_buffers(dma_test_buffers_t* bufs);
bool run_dma_test(dma_test_buffers_t* bufs, bool use_cache_ops);

#endif // DMA_TEST_COMMON_H