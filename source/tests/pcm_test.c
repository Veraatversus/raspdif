#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "unity.h"
#include "../include/bcm283x/bcm283x_pcm.h"
#include "../include/bcm283x/bcm283x_clock.h"
#include "../include/memory.h"

void setUp(void) {
    // Initialize test environment
    mem_init();
}

void tearDown(void) {
    // Clean up after each test
    mem_cleanup();
}

void test_PCM_Init(void) {
    // Test PCM initialization with default settings
    PCM_Init();
    
    // Verify PCM is disabled during initialization
    TEST_ASSERT_EQUAL(0, (PCM->CS_A & PCM_CS_A_EN));
    
    // Verify FIFO is cleared
    TEST_ASSERT_NOT_EQUAL(0, (PCM->CS_A & PCM_CS_A_TXCLR));
    
    // Verify default mode is set (I2S mode)
    TEST_ASSERT_EQUAL(PCM_MODE_I2S, (PCM->MODE_A & PCM_MODE_FLEN_MASK));
}

void test_PCM_SetSampleRate(void) {
    uint32_t target_rate = 44100;
    PCM_SetSampleRate(target_rate);
    
    // Calculate expected clock divider
    uint32_t base_clock = BCM283X_PCM_CLK_RATE;
    uint32_t expected_divider = base_clock / (target_rate * 2 * 32);
    
    // Verify clock divider is set correctly
    TEST_ASSERT_EQUAL(expected_divider, (PCM->MODE_A & PCM_MODE_CLK_DIS));
}

void test_PCM_Enable(void) {
    PCM_Init();
    PCM_Enable();
    
    // Verify PCM is enabled
    TEST_ASSERT_NOT_EQUAL(0, (PCM->CS_A & PCM_CS_A_EN));
    
    // Verify FIFO is not in reset state
    TEST_ASSERT_EQUAL(0, (PCM->CS_A & PCM_CS_A_TXCLR));
}

void test_PCM_Disable(void) {
    PCM_Init();
    PCM_Enable();
    PCM_Disable();
    
    // Verify PCM is disabled
    TEST_ASSERT_EQUAL(0, (PCM->CS_A & PCM_CS_A_EN));
}

void test_PCM_FIFOLevel(void) {
    PCM_Init();
    
    // FIFO should be empty after initialization
    TEST_ASSERT_EQUAL(0, PCM_GetTxFIFOLevel());
    
    // Write some data to FIFO
    PCM->FIFO_A = 0x12345678;
    PCM->FIFO_A = 0x87654321;
    
    // Verify FIFO level is 2
    TEST_ASSERT_EQUAL(2, PCM_GetTxFIFOLevel());
}

void test_PCM_InterruptHandling(void) {
    PCM_Init();
    
    // Enable TX interrupt
    PCM_EnableInterrupt(PCM_INT_TX);
    TEST_ASSERT_NOT_EQUAL(0, (PCM->INTEN_A & PCM_INT_TX));
    
    // Disable TX interrupt
    PCM_DisableInterrupt(PCM_INT_TX);
    TEST_ASSERT_EQUAL(0, (PCM->INTEN_A & PCM_INT_TX));
    
    // Verify interrupt status is cleared
    TEST_ASSERT_EQUAL(0, (PCM->INTSTC_A & PCM_INT_TX));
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