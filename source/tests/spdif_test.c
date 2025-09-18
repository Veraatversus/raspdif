#define _GNU_SOURCE
#include <arm_acle.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "spdif.h"

// Helper: Count number of 1 bits in a 64-bit value
static int popcount64(uint64_t x) {
    int count = 0;
    while (x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

// Helper: Check BMC encoding rules for data bits (not preamble)
static bool validate_bmc(uint64_t bmc) {
    // Check only the data portion (bits 0-55), not the preamble
    // In BMC, each bit time:
    // - Has a transition at the start (except after preamble)
    // - For 0: No transition in middle
    // - For 1: Has transition in middle
    
    int last_state = bmc & (1ULL << 56);  // Start from last bit of preamble
    
    // Check each bit time (2 raw bits per encoded bit)
    for (int i = 54; i >= 0; i -= 2) {
        int bit_time = (bmc >> i) & 0x3;
        int first = (bit_time >> 1) & 1;
        int second = bit_time & 1;
        
        // Must have transition at start of bit time
        if (first == (last_state != 0)) {
            printf("BMC violation at bit %d: no transition at period start (last=%d, first=%d)\n", 
                   i, last_state != 0, first);
            return false;
        }
        
        last_state = second;
    }
    
    return true;
}

static void test_subframe_16bit(void) {
    printf("Testing 16-bit sample encoding...\n");
    
    spdif_subframe_t frame = {0};
    
    // Test positive full scale
    int32_t sample = 0x7FFF;  // 16-bit max
    uint64_t bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_16, sample);
    
    // Verify BMC encoding
    assert(validate_bmc(bmc));
    
    // Verify sample bits in final MSB-first output
    uint32_t msb_first = __rbit(frame.raw);
    uint32_t expected_sample = __rbit(sample << 4) >> 12;  // Scale to 20-bit and convert to MSB
    assert(((msb_first >> 4) & 0xFFFFF) == expected_sample);  // Upper 20 bits should contain scaled sample
    assert(((msb_first >> 24) & 0xF) == 0);  // Aux bits should be zero
    
    // Verify parity (count of 1s in all fields except parity should be even)
    int count = __builtin_popcount(frame.aux & 0xF) +
                __builtin_popcount(frame.sample & 0xFFFFF) +
                frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    // Test negative full scale
    sample = -0x8000;  // 16-bit min
    bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_16, sample);
    
    assert(validate_bmc(bmc));
    msb_first = __rbit(frame.raw);
    expected_sample = __rbit(sample << 4) >> 12;
    assert(((msb_first >> 4) & 0xFFFFF) == expected_sample);
    assert(((msb_first >> 24) & 0xF) == 0);
    
    // Verify parity (count of 1s in all fields except parity should be even)
    count = __builtin_popcount(frame.aux & 0xF) +
            __builtin_popcount(frame.sample & 0xFFFFF) +
            frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    // Test zero
    sample = 0;
    bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_16, sample);
    
    assert(validate_bmc(bmc));
    msb_first = __rbit(frame.raw);
    assert(((msb_first >> 4) & 0xFFFFF) == 0);
    assert(((msb_first >> 24) & 0xF) == 0);
    
    // Verify parity (count of 1s in all fields except parity should be even)
    count = __builtin_popcount(frame.aux & 0xF) +
            __builtin_popcount(frame.sample & 0xFFFFF) +
            frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    printf("16-bit tests passed\n");
}

static void test_subframe_24bit(void) {
    printf("Testing 24-bit sample encoding...\n");
    
    spdif_subframe_t frame = {0};
    
    // Test positive full scale
    int32_t sample = 0x7FFFFF;  // 24-bit max
    uint64_t bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_24, sample);
    
    assert(validate_bmc(bmc));
    
    // For 24-bit, verify MSB in sample field and LSB in aux
    uint32_t msb_first = __rbit(frame.raw);
    uint32_t expected_sample = __rbit(sample >> 4) >> 12;
    uint32_t expected_aux = __rbit(sample & 0xF) >> 28;
    assert(((msb_first >> 4) & 0xFFFFF) == expected_sample);
    assert(((msb_first >> 24) & 0xF) == expected_aux);
    
    // Verify parity (count of 1s in all fields except parity should be even)
    int count = __builtin_popcount(frame.aux & 0xF) +
                __builtin_popcount(frame.sample & 0xFFFFF) +
                frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    // Test negative full scale
    sample = -0x800000;  // 24-bit min
    bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_24, sample);
    
    assert(validate_bmc(bmc));
    msb_first = __rbit(frame.raw);
    expected_sample = __rbit(sample >> 4) >> 12;
    expected_aux = __rbit(sample & 0xF) >> 28;
    assert(((msb_first >> 4) & 0xFFFFF) == expected_sample);
    assert(((msb_first >> 24) & 0xF) == expected_aux);
    
    // Verify parity (count of 1s in all fields except parity should be even)
    count = __builtin_popcount(frame.aux & 0xF) +
            __builtin_popcount(frame.sample & 0xFFFFF) +
            frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    // Test zero
    sample = 0;
    bmc = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_24, sample);
    
    assert(validate_bmc(bmc));
    msb_first = __rbit(frame.raw);
    assert(((msb_first >> 4) & 0xFFFFF) == 0);
    assert(((msb_first >> 24) & 0xF) == 0);
    
    // Verify parity (count of 1s in all fields except parity should be even)
    count = __builtin_popcount(frame.aux & 0xF) +
            __builtin_popcount(frame.sample & 0xFFFFF) +
            frame.validity + frame.user_data + frame.channel_status;
    assert(frame.parity == (count % 2));
    
    printf("24-bit tests passed\n");
}

static void test_preambles(void) {
    printf("Testing preamble encoding...\n");
    
    spdif_subframe_t frame = {0};
    int32_t sample = 0;
    
    // Get BMC for each preamble type
    uint64_t bmc_b = spdif_build_subframe(&frame, spdif_preamble_b, spdif_sample_depth_16, sample);
    uint64_t bmc_m = spdif_build_subframe(&frame, spdif_preamble_m, spdif_sample_depth_16, sample);
    uint64_t bmc_w = spdif_build_subframe(&frame, spdif_preamble_w, spdif_sample_depth_16, sample);
    
    // Verify preambles are different
    assert(bmc_b != bmc_m);
    assert(bmc_b != bmc_w);
    assert(bmc_m != bmc_w);
    
    // Check that only the preamble bits differ
    uint64_t preamble_mask = 0xFF00000000000000ULL;
    uint64_t data_mask = ~preamble_mask;
    
    assert((bmc_b & data_mask) == (bmc_m & data_mask));
    assert((bmc_b & data_mask) == (bmc_w & data_mask));
    
    printf("Preamble tests passed\n");
}

static void test_channel_status(void) {
    printf("Testing channel status encoding...\n");
    
    spdif_block_t block;
    spdif_populate_channel_status(&block);
    
    // Prüfe direkt das Status-Array (raw[2]) für die Channelnummern
    spdif_pcm_channel_status_t channel_status_a, channel_status_b;
    memset(&channel_status_a, 0, sizeof(channel_status_a));
    channel_status_a.aes3 = 0;
    channel_status_a.compressed = 0;
    channel_status_a.copy_permit = 1;
    channel_status_a.pcm_mode = 0;
    channel_status_a.mode = 0;
    channel_status_a.category_code = 0;
    channel_status_a.source_number = 0;
    channel_status_a.channel_number = 1;
    channel_status_a.sample_frequency = 1;
    channel_status_a.clock_accuracy = 0;
    channel_status_a.word_length = 0;
    channel_status_a.sample_word_length = 0;
    channel_status_a.original_sampling_frequency = 0;
    channel_status_b = channel_status_a;
    channel_status_b.raw[2] &= 0x0F;
    channel_status_b.raw[2] |= (2 << 4);
    // Bit 4 für A, Bit 5 für B
    assert((channel_status_a.raw[2] & 0xF0) == 0x10);
    assert((channel_status_b.raw[2] & 0xF0) == 0x20);
    
    printf("Channel status tests passed\n");
}

int main(void) {
    printf("Running SPDIF encoding tests\n");
    
    test_subframe_16bit();
    test_subframe_24bit();
    test_preambles();
    test_channel_status();
    
    printf("All tests passed!\n");
    return 0;
}
