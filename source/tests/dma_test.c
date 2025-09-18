#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include "bcm283x.h"
#include "bcm_host.h"
#include "bcm283x_dma.h"
#include "cache_ops.h"
#include "memory.h"
#include "types.h"
#include "unity.h"
#include "dma_test_common.h"

// DMA-Konfigurationskonstanten
#define DMA_BIT_WIDTH_MASK  0x03

void setUp(void) {
    // Initialize test environment
    if (!bcm_host_init()) {
        printf("BCM Host initialization failed\n");
        exit(1);
    }
}

void tearDown(void) {
    // Clean up after each test
    bcm_host_deinit();
}

void test_DMA_ChannelAlignment(void) {
    dma_test_buffers_t bufs = {0};
    TEST_ASSERT_TRUE_MESSAGE(setup_test_buffers(&bufs), "Buffer setup failed");

    // Test 8-bit transfers
    bufs.cb_virt->transfer_information.SRC_WIDTH = DMA_WIDTH_8BIT & DMA_BIT_WIDTH_MASK;
    bufs.cb_virt->transfer_information.DEST_WIDTH = DMA_WIDTH_8BIT & DMA_BIT_WIDTH_MASK;
    TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), "8-bit transfer failed");

    // Test 16-bit transfers
    bufs.cb_virt->transfer_information.SRC_WIDTH = DMA_WIDTH_16BIT & DMA_BIT_WIDTH_MASK;
    bufs.cb_virt->transfer_information.DEST_WIDTH = DMA_WIDTH_16BIT & DMA_BIT_WIDTH_MASK;
    TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), "16-bit transfer failed");

    // Test 32-bit transfers
    bufs.cb_virt->transfer_information.SRC_WIDTH = DMA_WIDTH_32BIT & DMA_BIT_WIDTH_MASK;
    bufs.cb_virt->transfer_information.DEST_WIDTH = DMA_WIDTH_32BIT & DMA_BIT_WIDTH_MASK;
    TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), "32-bit transfer failed");

    cleanup_test_buffers(&bufs);
}

void test_DMA_BurstTransfers(void) {
    dma_test_buffers_t bufs = {0};
    TEST_ASSERT_TRUE_MESSAGE(setup_test_buffers(&bufs), "Buffer setup failed");

    // Test verschiedene Burst-Längen
    uint8_t burst_lengths[] = {0, 4, 8, 16};
    for (size_t i = 0; i < sizeof(burst_lengths)/sizeof(burst_lengths[0]); i++) {
        bufs.cb_virt->transfer_information.BURST_LENGTH = burst_lengths[i];
        char message[64];
        snprintf(message, sizeof(message), "DMA transfer failed with burst length %u", burst_lengths[i]);
        TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), message);
    }

    cleanup_test_buffers(&bufs);
}

// Test für Interrupt-Handling
volatile bool interrupt_received = false;

void dma_interrupt_handler(void) {
    interrupt_received = true;
}

void test_DMA_InterruptHandling(void) {
    dma_test_buffers_t bufs = {0};
    TEST_ASSERT_TRUE_MESSAGE(setup_test_buffers(&bufs), "Buffer setup failed");

    // Interrupt-Handler registrieren
    bcm283x_dma_register_interrupt_handler(dma_channel_0, dma_interrupt_handler);
    
    // Interrupt aktivieren
    bufs.cb_virt->transfer_information.INTEN = 1;
    interrupt_received = false;
    
    // DMA-Transfer starten
    TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), "DMA transfer failed");
    
    // Prüfen, ob Interrupt empfangen wurde
    TEST_ASSERT_TRUE_MESSAGE(interrupt_received, "DMA interrupt not received");

    // Interrupt-Handler entfernen
    bcm283x_dma_register_interrupt_handler(dma_channel_0, NULL);
    
    cleanup_test_buffers(&bufs);
}

void test_DMA_2DTransfer(void) {
    dma_test_buffers_t bufs = {0};
    TEST_ASSERT_TRUE_MESSAGE(setup_test_buffers(&bufs), "Buffer setup failed");

    // 2D-Transfer konfigurieren (4x4 Matrix mit 32-bit Werten)
    bufs.cb_virt->transfer_information.TDMODE = 1;
    bufs.cb_virt->transfer_length.XLENGTH = 16;  // 4 * sizeof(uint32_t)
    bufs.cb_virt->transfer_length.YLENGTH = 4;
    bufs.cb_virt->stride.S_STRIDE = 32;  // Nächste Zeile nach 8 Worten
    bufs.cb_virt->stride.D_STRIDE = 32;

    TEST_ASSERT_TRUE_MESSAGE(run_dma_test(&bufs, true), "2D DMA transfer failed");

    cleanup_test_buffers(&bufs);
}

int main(void) {
    if (geteuid() != 0) {
        printf("Tests müssen als Root ausgeführt werden\n");
        return 77;
    }

    if (!bcm_host_is_model_pi4()) {
        printf("Tests müssen auf einem Raspberry Pi 4 ausgeführt werden\n");
        return 77;
    }

    // BCM-Peripherie initialisieren
    void* bcm = memory_map_physical(bcm_host_get_peripheral_address(), 
                                  bcm_host_get_peripheral_size());
    if (!bcm) {
        printf("Konnte BCM-Peripherie nicht mappen\n");
        return 1;
    }

    bcm283x_dma_init(bcm + DMA_BASE_OFFSET);

    UNITY_BEGIN();
    
    RUN_TEST(test_DMA_ChannelAlignment);
    RUN_TEST(test_DMA_BurstTransfers);
    RUN_TEST(test_DMA_InterruptHandling);
    RUN_TEST(test_DMA_2DTransfer);
    
    munmap(bcm, bcm_host_get_peripheral_size());
    
    return UNITY_END();
}