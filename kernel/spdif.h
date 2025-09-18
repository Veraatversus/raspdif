#ifndef __SPDIF_KERNEL__
#define __SPDIF_KERNEL__

#include <linux/types.h> // For u32, u8, u64

#define SPDIF_FRAME_COUNT 192

typedef enum spdif_sample_depth_t
{
  spdif_sample_depth_16,
  spdif_sample_depth_20,
  spdif_sample_depth_24, // May or may not be supported
} spdif_sample_depth_t;

typedef enum spdif_preamble_t
{
  spdif_preamble_m, // 1st sub-frame, left channel
  spdif_preamble_w, // 2nd sub-frame, right channel
  spdif_preamble_b, // 1st sub-frame, left channel, start of block
} spdif_preamble_t;

typedef union spdif_pcm_channel_status_t
{
  struct
  {
    // Byte 0
    u8 aes3        : 1; // 0 for SPDIF
    u8 compressed  : 1; // 0 for PCM
    u8 copy_permit : 1;
    u8 pcm_mode    : 3; // 000 2 channel no pre-emphasis  TODO
    u8 mode        : 2; // Channel status format/mode 00

    // Byte 1
    u8 category_code;

    // Byte 2
    u8 source_number  : 4; // 000 Do not use
    u8 channel_number : 4; // 1 - Left channel, 2 - Right chanel

    // Byte 3
    u8 sample_frequency : 4; // 0 - 44.1 kHz, 1 - Not indicated
    u8 clock_accuracy   : 2;
    u8 _reserved        : 2;

    // Byte 4
    u8 word_length                 : 1; // 0 - 20 bit max sample length
    u8 sample_word_length          : 3; // 0 - Not indicated 1 - 16 bits
    u8 original_sampling_frequency : 4; // 0 not indicated

    u8 _reserved2[19];
  };
  u8 raw[24]; // 192 bits
} spdif_pcm_channel_status_t;

typedef union spdif_subframe_t
{
  struct
  {
    u32 preamble       : 4; // Preamble takes 4 bits of time but is not stored here
    u32 aux            : 4;
    u32 sample         : 20;
    u32 validity       : 1;
    u32 user_data      : 1;
    u32 channel_status : 1;
    u32 parity         : 1; // Even Parity. Set to make number of 1's even
  };
  u32 raw;
} spdif_subframe_t;

typedef struct spdif_frame_t
{
  spdif_subframe_t a;
  spdif_subframe_t b;
} spdif_frame_t;

typedef struct spdif_block_t
{
  spdif_frame_t frames[SPDIF_FRAME_COUNT];
} spdif_block_t;

u64 spdif_build_subframe(spdif_subframe_t* subframe, spdif_preamble_t preamble, spdif_sample_depth_t depth, s32 sample);
void spdif_populate_channel_status(spdif_block_t* block);

#endif // __SPDIF_KERNEL__
