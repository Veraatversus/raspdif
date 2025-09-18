#define _GNU_SOURCE
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>

#include "bcm283x.h"
#include "bcm_host.h"
#include "bcm283x_dma.h"
#include "cache_ops.h"
#include "memory.h"
#include "types.h"

#define TEST_BUFFER_SIZE 4096
#define TEST_PATTERN_COUNT 256

static const uint32_t test_patterns[TEST_PATTERN_COUNT] = {
    0x12345678, 0x87654321, 0xDEADBEEF, 0xCAFEBABE,
    // ... more patterns ...
};

// Test structure to hold DMA buffers and control blocks
typedef struct {
    memory_physical_t src_buf;
    memory_physical_t dst_buf;
    memory_physical_t cb_buf;
    void* src_virt;
    void* dst_virt;
    dma_control_block_t* cb_virt;
} dma_test_buffers_t;

static bool setup_test_buffers(dma_test_buffers_t* bufs) {
    // Allocate source buffer (physically contiguous)
    bufs->src_buf = memory_allocate_physical(TEST_BUFFER_SIZE);
    if (bufs->src_buf.handle < 0) {
        fprintf(stderr, "Failed to allocate source buffer\n");
        return false;
    }
    
    // Map source buffer to virtual address space
    bufs->src_virt = memory_map_physical(bufs->src_buf.address, TEST_BUFFER_SIZE);
    if (!bufs->src_virt) {
        fprintf(stderr, "Failed to map source buffer\n");
        return false;
    }

    // Allocate destination buffer
    bufs->dst_buf = memory_allocate_physical(TEST_BUFFER_SIZE);
    if (bufs->dst_buf.handle < 0) {
        fprintf(stderr, "Failed to allocate destination buffer\n");
        return false;
    }

    // Map destination buffer
    bufs->dst_virt = memory_map_physical(bufs->dst_buf.address, TEST_BUFFER_SIZE);
    if (!bufs->dst_virt) {
        fprintf(stderr, "Failed to map destination buffer\n");
        return false;
    }

    // Allocate control block (must be 256-bit aligned)
    bufs->cb_buf = memory_allocate_physical(sizeof(dma_control_block_t));
    if (bufs->cb_buf.handle < 0) {
        fprintf(stderr, "Failed to allocate control block\n");
        return false;
    }

    // Map control block
    bufs->cb_virt = memory_map_physical(bufs->cb_buf.address, sizeof(dma_control_block_t));
    if (!bufs->cb_virt) {
        fprintf(stderr, "Failed to map control block\n");
        return false;
    }

    // Verify control block alignment
    if (((uintptr_t)bufs->cb_virt & 0x1F) != 0) {
        fprintf(stderr, "Control block not 256-bit aligned\n");
        return false;
    }

    return true;
}

static void cleanup_test_buffers(dma_test_buffers_t* bufs) {
    if (bufs->src_virt)
        munmap(bufs->src_virt, TEST_BUFFER_SIZE);
    if (bufs->dst_virt)
        munmap(bufs->dst_virt, TEST_BUFFER_SIZE);
    if (bufs->cb_virt)
        munmap(bufs->cb_virt, sizeof(dma_control_block_t));
    
    memory_release_physical(&bufs->src_buf);
    memory_release_physical(&bufs->dst_buf);
    memory_release_physical(&bufs->cb_buf);
}

static bool run_dma_test(dma_test_buffers_t* bufs, bool use_cache_ops) {
    // Fill source buffer with test pattern
    for (size_t i = 0; i < TEST_BUFFER_SIZE/sizeof(uint32_t); i++) {
        ((uint32_t*)bufs->src_virt)[i] = test_patterns[i % TEST_PATTERN_COUNT];
    }
    
    // Clear destination buffer
    memset(bufs->dst_virt, 0, TEST_BUFFER_SIZE);

    // If using cache ops, flush source buffer to ensure DMA sees latest data
    if (use_cache_ops) {
        cache_flush_range(bufs->src_virt, TEST_BUFFER_SIZE);
    }

    // Setup DMA control block
    memset(bufs->cb_virt, 0, sizeof(dma_control_block_t));
    bufs->cb_virt->transfer_information.NO_WIDE_BURSTS = 0;
    bufs->cb_virt->transfer_information.PERMAP = 0;
    bufs->cb_virt->transfer_information.BURST_LENGTH = 0;
    bufs->cb_virt->transfer_information.SRC_DREQ = 0;
    bufs->cb_virt->transfer_information.SRC_IGNORE = 0;
    bufs->cb_virt->transfer_information.SRC_WIDTH = 0;
    bufs->cb_virt->transfer_information.SRC_INC = 1;
    bufs->cb_virt->transfer_information.DEST_DREQ = 0;
    bufs->cb_virt->transfer_information.DEST_IGNORE = 0;
    bufs->cb_virt->transfer_information.DEST_WIDTH = 0;
    bufs->cb_virt->transfer_information.DEST_INC = 1;
    bufs->cb_virt->transfer_information.WAIT_RESP = 0;
    bufs->cb_virt->transfer_information.TDMODE = 0;
    bufs->cb_virt->transfer_information.INTEN = 1;

    bufs->cb_virt->source_address = bufs->src_buf.address;
    bufs->cb_virt->destination_address = bufs->dst_buf.address;
    bufs->cb_virt->transfer_length.XLENGTH = TEST_BUFFER_SIZE;
    bufs->cb_virt->transfer_length.YLENGTH = 0;
    bufs->cb_virt->stride.S_STRIDE = 0;
    bufs->cb_virt->stride.D_STRIDE = 0;
    bufs->cb_virt->next_control_block = 0;

    // Start DMA transfer
    bcm283x_dma_reset(dma_channel_0);
    bcm283x_dma_set_control_block(dma_channel_0, bufs->cb_virt);
    bcm283x_dma_enable(dma_channel_0, true);

    // Wait for DMA to complete
    while (bcm283x_dma_active(dma_channel_0)) {
        usleep(100);
    }

    // If using cache ops, invalidate destination buffer to ensure CPU sees latest data
    if (use_cache_ops) {
        cache_invalidate_range(bufs->dst_virt, TEST_BUFFER_SIZE);
    }

    // Verify transfer
    bool success = true;
    for (size_t i = 0; i < TEST_BUFFER_SIZE/sizeof(uint32_t); i++) {
        if (((uint32_t*)bufs->dst_virt)[i] != test_patterns[i % TEST_PATTERN_COUNT]) {
            fprintf(stderr, "Data mismatch at offset %zu: expected 0x%08x, got 0x%08x\n",
                    i, test_patterns[i % TEST_PATTERN_COUNT], ((uint32_t*)bufs->dst_virt)[i]);
            success = false;
            break;
        }
    }

    return success;
}

int main(int argc, char* argv[]) {
    bool use_cache_ops = false;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--cache-ops") == 0) {
            use_cache_ops = true;
        }
    }

    printf("Running DMA cache test (cache ops %s)\n", use_cache_ops ? "enabled" : "disabled");

    if (geteuid() != 0) {
        fprintf(stderr, "This test must be run as root\n");
        return 77; // Special return code: test skipped
    }

    // Check if we're on a Pi
    if (!bcm_host_is_model_pi4()) {
        fprintf(stderr, "This test must be run on a Raspberry Pi 4\n");
        return 77; // Special return code: test skipped
    }

    // Initialize BCM peripherals
    void* bcm = memory_map_physical(bcm_host_get_peripheral_address(), bcm_host_get_peripheral_size());
    if (!bcm) {
        fprintf(stderr, "Failed to map BCM peripherals\n");
        return 1;
    }

    // Initialize DMA engine
    bcm283x_dma_init(bcm + DMA_BASE_OFFSET);

    // Setup test buffers
    dma_test_buffers_t bufs = {0};
    if (!setup_test_buffers(&bufs)) {
        fprintf(stderr, "Failed to setup test buffers\n");
        return 1;
    }

    // Run the test
    bool success = run_dma_test(&bufs, use_cache_ops);

    // Cleanup
    cleanup_test_buffers(&bufs);
    munmap(bcm, bcm_host_get_peripheral_size());

    printf("Test %s\n", success ? "PASSED" : "FAILED");
    return success ? 0 : 1;
}