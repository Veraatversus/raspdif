#ifndef __RASPDIF_KERNEL__
#define __RASPDIF_KERNEL__

#include <linux/types.h>
#include <linux/dma-mapping.h>
#include "bcm283x_dma.h"

#define RASPDIF_DEFAULT_SAMPLE_RATE 44.1e3 // 44.1 kHz
#define RASPDIF_DEFAULT_FORMAT      raspdif_format_s16le
#define RASPDIF_BUFFER_COUNT        3    // Number of entries in the circular buffer
#define RASPDIF_BUFFER_SIZE         2048 // Number of samples in each buffer entry. 128 (coded) bits per sample

typedef enum raspdif_format_t
{
  raspdif_format_s16le, // Signed 16 bit little endian
  raspdif_format_s24le, // Signed 24 bit little endian
} raspdif_format_t;

typedef struct raspdif_sample_t
{
  u32 msb;
  u32 lsb;
} raspdif_sample_t;

typedef struct raspdif_buffer_t
{
  struct
  {
    raspdif_sample_t a;
    raspdif_sample_t b;
  } sample[RASPDIF_BUFFER_SIZE];
} raspdif_buffer_t;

typedef struct raspdif_control_t
{
  dma_control_block_t control_blocks[RASPDIF_BUFFER_COUNT];
  raspdif_buffer_t buffers[RASPDIF_BUFFER_COUNT];
} raspdif_control_t;

#endif // __RASPDIF_KERNEL__
