#include <arm_acle.h>
#include <string.h>
#include "spdif.h"

#define TAG "SPDIF"

// Inverted if preceding bit state was 1
// Which shouldnt happen due to even parity
#define SPDIF_PREAMBLE_M 0xE2 // Sub-frame 1
#define SPDIF_PREAMBLE_W 0xE4 // Sub-frame 2
#define SPDIF_PREAMBLE_B 0xE8 // Sub-frame 1, start of block

/**
  @brief  Encode the provided 32 bit data into BMC with the provided preamble
  @param  preamble Preamble type for this subframe
  @param  data 32 bit sub-frame data to encode
  @retval uint64_t - BMC encoded subframe
*/
static uint64_t spdif_encode_biphase_mark(spdif_preamble_t preamble, uint32_t data)
{
  // LUT to BMC encode nibbles
  // Invert if last state was 1
  static uint8_t bmc_lut_0[16] = 
  {
    0xCC, 0xCD, 0xCB, 0xCA,
    0xD3, 0xD2, 0xD4, 0xD5,
    0xB3, 0xB2, 0xB4, 0xB5,
    0xAC, 0xAD, 0xAB, 0xAA,
  };

  union
  {
    uint8_t byte[8];
    uint64_t raw;
  } bmc;

  // Set preamble bits
  switch (preamble)
  {
    case spdif_preamble_b:
      bmc.byte[7] = SPDIF_PREAMBLE_B;
      break;
    case spdif_preamble_m:
      bmc.byte[7] = SPDIF_PREAMBLE_M;
      break;
    case spdif_preamble_w:
      bmc.byte[7] = SPDIF_PREAMBLE_W;
      break;
  }

  // Encode data a nibble at a time
  // Code is inversted if previous state was 1
  // Aux Data
  bmc.byte[6] = bmc_lut_0[(data >> 24) & 0xF]; // No need to check last state, preamble guarantees 0
  // Sample
  bmc.byte[5] = bmc_lut_0[(data >> 20) & 0xF] ^ -(int)(bmc.byte[6] & 1); // Branchless inversion yo!
  bmc.byte[4] = bmc_lut_0[(data >> 16) & 0xF] ^ -(int)(bmc.byte[5] & 1);
  bmc.byte[3] = bmc_lut_0[(data >> 12) & 0xF] ^ -(int)(bmc.byte[4] & 1);
  bmc.byte[2] = bmc_lut_0[(data >> 8) & 0xF] ^ -(int)(bmc.byte[3] & 1);
  bmc.byte[1] = bmc_lut_0[(data >> 4) & 0xF] ^ -(int)(bmc.byte[2] & 1);
  // Valid, User, Status, Parity
  bmc.byte[0] = bmc_lut_0[(data >> 0) & 0xF] ^ -(int)(bmc.byte[1] & 1);

  return bmc.raw;
}

/**
  @brief  Update and encode a SPDIF subframe with the provided sample and preamble
  @param  subframe SPDIF subframe buffer with channel status data
  @param  preamble Preamble type for this subframe
  @param  depth Bit depth of sample
  @param  sample PCM audio sample
  @retval uint64_t - BMC encoded subframe
*/
uint64_t spdif_build_subframe(spdif_subframe_t* subframe, spdif_preamble_t preamble, spdif_sample_depth_t depth, int32_t sample)
{
  // First set all the fields in LSB-first format
  switch (depth)
  {
    case spdif_sample_depth_16:
      // Scale up 16-bit sample to 20-bit. Because we convert to MSB-first later,
      // we need to shift in LSB-first format here.
  subframe->sample = sample << 4;  // Scale up 16-bit to 20-bit
      subframe->aux = 0;
      break;

    case spdif_sample_depth_20:
      subframe->sample = sample;
      subframe->aux = 0;
      break;

    case spdif_sample_depth_24:
      // For 24-bit, store MSBs in sample field and LSBs in aux
      subframe->sample = sample >> 4;
      subframe->aux = sample & 0xF;
      break;
  }

  subframe->validity = 0;     // 0 Indicates OK
  subframe->user_data = 0;
  subframe->channel_status = 0;
  subframe->parity = 0;       // Reset parity before calculating

  // Calculate parity based on the fields as they will be transmitted
  int count = 0;
  count += __builtin_popcount(subframe->aux & 0xF);
  count += __builtin_popcount(subframe->sample & 0xFFFFF);
  count += subframe->validity;
  count += subframe->user_data;
  count += subframe->channel_status;

  // Set parity to make total number of 1s even (including parity bit)
  subframe->parity = count % 2;

  // Get MSB-first version for transmission
  uint32_t msb_first = __rbit(subframe->raw);

  // Encode to biphase mark. PCM peripheral transmits MSBit first
  return spdif_encode_biphase_mark(preamble, msb_first);
}

/**
  @brief  Populate the SPDIF block with channel status data
  @param  block SPDIF block to populate
  @retval none
*/
void spdif_populate_channel_status(spdif_block_t* block)
{
  // Define the SPDIF channel status data
  spdif_pcm_channel_status_t channel_status_a;
  memset(&channel_status_a, 0, sizeof(spdif_pcm_channel_status_t));

  channel_status_a.aes3 = 0;        // SPDIF aka consumer use
  channel_status_a.compressed = 0;   // PCM
  channel_status_a.copy_permit = 1;  // No copy protection
  channel_status_a.pcm_mode = 0;     // 2 channel, no pre-emphasis
  channel_status_a.mode = 0;

  channel_status_a.category_code = 0; // General

  channel_status_a.source_number = 0;  // Not indicated
  channel_status_a.channel_number = 1; // Left channel

  channel_status_a.sample_frequency = 1; // Not indicated
  channel_status_a.clock_accuracy = 0;   // Level 2 TODO What is L2?

  channel_status_a.word_length = 0;                  // Max sample length is 20 bits. TODO If we do S24LE this should probably change?
  channel_status_a.sample_word_length = 0;           // Not indicated
  channel_status_a.original_sampling_frequency = 0;  // Not indicated

  // Duplicate channel status for B und setze channel_number explizit im Byte 2
  spdif_pcm_channel_status_t channel_status_b = channel_status_a;
  channel_status_b.raw[2] &= 0x0F; // lösche obere 4 Bit
  channel_status_b.raw[2] |= (2 << 4); // setze Channelnummer 2 (Right) in Bits 4-7

  // Copy channel status into each frame (MSB-first, Bit 0 = MSB of Byte 0)
  for (uint8_t i = 0; i < SPDIF_FRAME_COUNT; i++)
  {
    spdif_frame_t* frame = &block->frames[i];
    // Für A: Bit (7 - (i % 8)) aus raw[i / 8] von channel_status_a
    frame->a.channel_status = (channel_status_a.raw[i / 8] >> (7 - (i % 8))) & 1;
    // Für B: Bit (7 - (i % 8)) aus raw[i / 8] von channel_status_b
    frame->b.channel_status = (channel_status_b.raw[i / 8] >> (7 - (i % 8))) & 1;
  }
}
