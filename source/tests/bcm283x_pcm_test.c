#include "bcm283x/bcm283x_pcm_test.h"
#include "bcm283x/bcm283x_pcm.h"

bcm283x_pcm_t* test_pcm;

void PCM_Init(void) {
    pcm_configuration_t config = {
        .frame_sync = {
            .length = 1,
            .invert = false,
            .mode = pcm_frame_sync_master
        },
        .clock = {
            .invert = false,
            .mode = pcm_clock_master
        },
        .frame = {
            .tx_mode = pcm_frame_unpacked,
            .rx_mode = pcm_frame_unpacked,
            .length = 2
        },
        .fifo = {
            .tx_threshold = pcm_tx_threshold_empty,
            .rx_threshold = pcm_rx_threshold_full
        }
    };

    bcm283x_pcm_init(test_pcm);
    bcm283x_pcm_reset();  // Reset PCM peripheral
    bcm283x_pcm_configure(&config);
    bcm283x_pcm_clear_fifos();  // Clear FIFOs
}

void PCM_SetSampleRate(uint32_t rate) {
    // Create a volatile pointer to mode register
    volatile pcm_mode_t* mode = &test_pcm->MODE_A;

    // Set clock divider based on sample rate
    mode->CLK_DIS = 100000000 / (rate * 2 * 32);  // 100MHz base clock, 32-bit frames
}

void PCM_Enable(void) {
    bcm283x_pcm_enable(true, false);  // Enable only TX
}

void PCM_Disable(void) {
    bcm283x_pcm_enable(false, false); // Disable both TX and RX
}

uint32_t PCM_GetTxFIFOLevel(void) {
    return test_pcm->CS_A.TXD;  // Return TX FIFO level
}

void PCM_EnableInterrupt(uint32_t interrupt) {
    if (interrupt & PCM_INT_TX) {
        test_pcm->INTEN_A.TXW = 1;
    }
}

void PCM_DisableInterrupt(uint32_t interrupt) {
    if (interrupt & PCM_INT_TX) {
        test_pcm->INTEN_A.TXW = 0;
    }
}