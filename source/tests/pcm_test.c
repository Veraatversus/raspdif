#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include "unity.h"
#include "bcm283x/bcm283x_pcm.h"
#include "bcm283x/bcm283x_clock.h"
#include "bcm283x/bcm283x.h"
#include "memory.h"
#include "types.h"
#include "bcm_host.h"
#include "bcm283x/bcm283x_pcm_test.h"

// PCM Register definitions
#define PCM_CS_A_EN         (1 << 0)
#define PCM_CS_A_TXCLR      (1 << 3)
#define PCM_MODE_FLEN_MASK  0x3ff
#define PCM_MODE_I2S        1
#define PCM_MODE_CLK_DIS    (1 << 28)
#define PCM_INT_TX          (1 << 4)

#define BCM283X_PCM_CLK_RATE 100000000  // 100MHz base clock

static bcm283x_pcm_t* test_pcm = NULL;

void setUp(void) {
    // Initialize test environment
    if (!bcm_host_init()) {
        printf("BCM Host initialization failed\n");
        exit(1);
    }

    off_t pcm_phys_addr = bcm_host_get_peripheral_address() + PCM_BASE_OFFSET;
    size_t pcm_size = sizeof(bcm283x_pcm_t);

    printf("Mapping PCM at physical address 0x%lx, size %zu\n", 
           pcm_phys_addr, pcm_size);

    void* pcm_virtual = memory_map_physical(pcm_phys_addr, pcm_size);
    if (!pcm_virtual) {
        printf("Failed to map PCM peripheral\n");
        exit(1);
    }

    test_pcm = (bcm283x_pcm_t*)pcm_virtual;
    printf("PCM mapped at virtual address %p\n", test_pcm);
    
    if (!test_pcm) {
        printf("Failed to map PCM registers\n");
        exit(1);
    }    bcm283x_pcm_init(test_pcm);  // This will set the global pcm pointer
}

void tearDown(void) {
    // Clean up after each test
    if (test_pcm) {
        pcm = NULL;  // Reset global pcm pointer
        munmap(test_pcm, sizeof(bcm283x_pcm_t));
        test_pcm = NULL;
    }
    bcm_host_deinit();
}

void test_PCM_Init(void) {
    // Test PCM initialization with default settings
    // Reset PCM to known state
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();
    
    // Verify PCM is configured correctly
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->CS_A.EN);  // Should be disabled
    TEST_ASSERT_EQUAL_UINT32(1, test_pcm->CS_A.TXCLR);  // FIFO should be in clear state
}

void test_PCM_SetSampleRate(void) {
    uint32_t target_rate = 44100;  // Standard audio rate
    
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();  // Initialize first
    PCM_SetSampleRate(target_rate);
    
    // Calculate expected divider: 100MHz / (44.1kHz * 2 * 32)
    uint32_t expected_divider = 35;  // ~35.37, rounded down
    
    TEST_ASSERT_EQUAL_UINT32(expected_divider, test_pcm->MODE_A.CLK_DIS);
}

void test_PCM_Enable(void) {
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();  // Start from known state
    PCM_Enable();
    
    TEST_ASSERT_EQUAL_UINT32(1, test_pcm->CS_A.EN);  // Should be enabled
    TEST_ASSERT_EQUAL_UINT32(1, test_pcm->CS_A.TXON);  // TX should be enabled
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->CS_A.RXON);  // RX should be disabled
}

void test_PCM_Disable(void) {
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();  // Start from known state
    PCM_Enable();  // Enable first
    PCM_Disable();  // Then disable
    
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->CS_A.EN);  // Should be disabled
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->CS_A.TXON);  // TX should be disabled
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->CS_A.RXON);  // RX should be disabled
}

void test_PCM_FIFOLevel(void) {
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();  // Start from known state
    
    // Initial FIFO level should be 0
    TEST_ASSERT_EQUAL_UINT32(0, PCM_GetTxFIFOLevel());
    
    // Write some data to FIFO (if hardware supports it)
    test_pcm->FIFO_A = 0x12345678;
    test_pcm->FIFO_A = 0x87654321;
    
    // Note: In a real hardware environment, we'd need to wait for the FIFO
    // to actually accept the data. For now, we just verify the TX data bit
    TEST_ASSERT_EQUAL_UINT32(1, test_pcm->CS_A.TXD);
}

void test_PCM_InterruptHandling(void) {
    pcm = test_pcm;  // Set global pointer first
    PCM_Init();  // Start from known state
    
    // Enable TX interrupt
    PCM_EnableInterrupt(PCM_INT_TX);
    TEST_ASSERT_EQUAL_UINT32(1, test_pcm->INTEN_A.TXW);
    
    // Disable TX interrupt
    PCM_DisableInterrupt(PCM_INT_TX);
    TEST_ASSERT_EQUAL_UINT32(0, test_pcm->INTEN_A.TXW);
}

int main(void) {
    UNITY_BEGIN();
    
    RUN_TEST(test_PCM_Init);
    RUN_TEST(test_PCM_SetSampleRate);
    RUN_TEST(test_PCM_Enable);
    RUN_TEST(test_PCM_Disable);
    RUN_TEST(test_PCM_FIFOLevel);
    RUN_TEST(test_PCM_InterruptHandling);
    
    return UNITY_END();
}