#ifndef __RASPDIF__
#define __RASPDIF__

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "bcm283x/bcm283x_dma.h"

#define RASPDIF_DEFAULT_SAMPLE_RATE 44.1e3 // 44.1 kHz
#define RASPDIF_DEFAULT_FORMAT      raspdif_format_s16le
#define RASPDIF_DEFAULT_BUFFER_SIZE         2048 // Number of samples in each buffer entry. 128 (coded) bits per sample
#define RASPDIF_DEFAULT_BUFFER_COUNT        3    // Number of entries in the circular buffer

typedef struct raspdif_buffer_params_t
{
  int buffer_size;
  int buffer_count;
} raspdif_buffer_params_t;

typedef enum raspdif_format_t
{
  raspdif_format_s16le, // Signed 16 bit little endian
  raspdif_format_s24le, // Signed 24 bit little endian
} raspdif_format_t;

typedef struct raspdif_sample_t
{
  struct {
    uint32_t msb;
    uint32_t lsb;
  } a, b;
} raspdif_sample_t;

typedef struct raspdif_buffer_t
{
  raspdif_sample_t sample[1];
} raspdif_buffer_t;

typedef struct raspdif_control_t
{
  dma_control_block_t* control_blocks;
  raspdif_buffer_t* buffers;
} raspdif_control_t;

#endif