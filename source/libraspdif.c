#include <argp.h>
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/poll.h>
#include <unistd.h>

#include "bcm283x.h"
#include "libraspdif.h"
#include "log.h"
#include "memory.h"
#include "rpi_hardware.h"
#include "spdif.h"
#include "types.h"
#include "utils.h"

#define TAG "LIBRASPDIF"

// Static seed for Xorshift PRNG
static uint32_t xorshift_state = 123456789;

/**
 * @brief A fast, simple Xorshift32 pseudo-random number generator.
 * 
 * This function generates a 32-bit pseudo-random number using the Xorshift algorithm.
 * It's used here as a faster alternative to `rand()` for dithering noise generation.
 * The state is updated internally.
 *
 * @return A 32-bit pseudo-random unsigned integer.
 */
static uint32_t xorshift32(void) {
    uint32_t x = xorshift_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    xorshift_state = x;
    return x;
}

/**
 * @brief Internal structure representing a raspdif handle.
 * 
 * This structure holds all the necessary state and configuration for a single
 * S/PDIF output instance, including DMA channels, memory mappings, hardware
 * parameters, buffer management, and dithering error states.
 */
struct raspdif_handle_s
{
  memory_physical_t memory;             /**< Physical memory allocation details for DMA buffers. */
  dma_channel_t dma_channel;            /**< The DMA channel used for transferring audio data. */
  struct
  {
    raspdif_control_t* bus;            /**< Bus address mapping for DMA control blocks and buffers. */
    raspdif_control_t* virtual;        /**< Virtual address mapping for DMA control blocks and buffers. */
  } control;

  raspdif_hw_params_t params;           /**< Hardware parameters like sample rate, format, and GPIO. */
  raspdif_buffer_params_t buffer_params;/**< Buffer configuration (size and count). */
  spdif_block_t spdif_block;            /**< S/PDIF block structure for channel status and frames. */
  uint8_t current_buffer_idx;           /**< Index of the current buffer being filled. */
  bool is_playing;                      /**< Flag indicating if audio playback is active. */
  bool pcm_on;                          /**< Flag indicating if the PCM peripheral is enabled. */
  uint32_t written_frames;              /**< Total number of frames written since playback started. */
  int32_t dither_error_a;               /**< Dithering error accumulation for channel A. */
  int32_t dither_error_b;               /**< Dithering error accumulation for channel B. */
};

/**
 * @brief Generates DMA control blocks for circular buffer operation.
 * 
 * This function sets up a chain of DMA control blocks (CBs) to transfer audio data
 * from the allocated buffers to the PCM peripheral's FIFO. The CBs are configured
 * for circular operation, meaning the last CB points back to the first, creating
 * a continuous playback loop.
 *
 * @param handle A pointer to the raspdif handle containing DMA and buffer information.
 */
static void raspdif_generate_dma_control_blocks(raspdif_handle_t* handle)
{
  bcm283x_pcm_t* b_pcm = (bcm283x_pcm_t*)(rpi_get_peripheral_address() + PCM_BASE_OFFSET);

  memset((void*)handle->control.virtual->control_blocks, 0, handle->buffer_params.buffer_count * sizeof(dma_control_block_t));

  size_t buffer_size = sizeof(raspdif_buffer_t) + sizeof(raspdif_sample_t) * handle->buffer_params.buffer_size;

  for (size_t i = 0; i < handle->buffer_params.buffer_count; i++)
  {
    dma_control_block_t* control = &handle->control.virtual->control_blocks[i];

    control->transfer_information.NO_WIDE_BURSTS = 1;
    control->transfer_information.PERMAP = DMA_DREQ_PCM_TX;
    control->transfer_information.DEST_DREQ = 1;
    control->transfer_information.WAIT_RESP = 1;
    control->transfer_information.SRC_INC = 1;

    control->source_address = PTR32_CAST((uint8_t*)handle->control.bus->buffers + i * buffer_size);
    control->destination_address = PTR32_CAST(&b_pcm->FIFO_A);
    control->transfer_length.XLENGTH = buffer_size;

    control->next_control_block = PTR32_CAST(&handle->control.bus->control_blocks[(i + 1) % handle->buffer_params.buffer_count]);
  }
}

/**
 * @brief Applies TPDF (Triangular Probability Density Function) dithering with error feedback.
 * 
 * This function adds a small amount of pseudo-random noise to a sample and applies
 * error feedback to reduce quantization distortion. It uses the Xorshift32 PRNG
 * for efficient noise generation.
 *
 * @param sample The input audio sample (e.g., 24-bit). 
 * @param error A pointer to an integer accumulating the quantization error from previous samples.
 *              This error is fed back into the current sample to shape the noise.
 * @return The dithered audio sample.
 */
static int32_t dither(int32_t sample, int32_t* error)
{
  // Simple TPDF dither
  // Using Xorshift for faster pseudo-random number generation than rand()
  int32_t dither_noise = (int32_t)xorshift32() - (int32_t)xorshift32();
  int32_t dithered_sample = sample + dither_noise;

  // Apply error feedback
  dithered_sample += *error;
  *error = dithered_sample % 256; // Assuming 8-bit quantization error

  return dithered_sample;
}

/**
 * @brief Creates and initializes a new libraspdif handle. 
 *
 * This function allocates memory for the libraspdif handle, initializes buffer
 * parameters, sets up physical memory for DMA, maps it to virtual memory, 
 * generates DMA control blocks, and configures the DMA channel.
 *
 * @param params A pointer to the desired buffer parameters (size and count).
 * @return A pointer to the newly created `raspdif_handle_t` on success, or NULL on failure.
 */
raspdif_handle_t* libraspdif_create(const raspdif_buffer_params_t* params)
{
  raspdif_handle_t* handle = calloc(1, sizeof(raspdif_handle_t));
  if (!handle)
  {
    LOGE(TAG, "Failed to allocate handle");
    return NULL;
  }
  handle->buffer_params = *params;

  handle->dither_error_a = 0;
  handle->dither_error_b = 0;

  size_t control_block_size = sizeof(dma_control_block_t) * handle->buffer_params.buffer_count;
  size_t buffer_size = sizeof(raspdif_buffer_t) + sizeof(raspdif_sample_t) * (handle->buffer_params.buffer_size - 1);
  size_t total_buffer_size = buffer_size * handle->buffer_params.buffer_count;
  size_t total_alloc_size = control_block_size + total_buffer_size;

  if (buffer_size > UINT16_MAX) {
      LOGF(TAG, "Buffer size is too large.\n");
      free(handle);
      return NULL;
  }

  bcm283x_init();

  handle->dma_channel = rpi_is_pi4() ? dma_channel_5 : dma_channel_13;
  LOGD(TAG, "Initializing with DMA channel %d.", handle->dma_channel);

  handle->memory = memory_allocate_physical(total_alloc_size);
  if (handle->memory.address == PTR32_NULL)
  {
    LOGF(TAG, "Failed to allocate physical memory.\n");
    free(handle);
    return NULL;
  }

  uint8_t* bus_base = (uint8_t*)(uintptr_t)handle->memory.address;
  uint8_t* physical_base = (uint8_t*)((uintptr_t)bus_base - rpi_get_sdram_address());
  uint8_t* virtual_base = (uint8_t*)memory_map_physical((off_t)physical_base, total_alloc_size);
  if (virtual_base == NULL)
  {
    memory_release_physical(&handle->memory);
    LOGF(TAG, "Failed to map physical memory.\n");
    free(handle);
    return NULL;
  }

  handle->control.bus = (raspdif_control_t*)bus_base;
  handle->control.virtual = (raspdif_control_t*)virtual_base;

  handle->control.virtual->control_blocks = (dma_control_block_t*)virtual_base;
  handle->control.virtual->buffers = (raspdif_buffer_t*)(virtual_base + control_block_size);
  handle->control.bus->control_blocks = (dma_control_block_t*)bus_base;
  handle->control.bus->buffers = (raspdif_buffer_t*)(bus_base + control_block_size);

  raspdif_generate_dma_control_blocks(handle);

  bcm283x_dma_reset(handle->dma_channel);
  bcm283x_dma_set_control_block(handle->dma_channel, handle->control.bus->control_blocks);

  return handle;
}


/**
 * @brief Destroys a libraspdif handle and frees associated resources.
 * 
 * This function stops any ongoing audio playback, disables the PCM clock,
 * releases physical memory, and frees the handle itself.
 *
 * @param handle A pointer to the `raspdif_handle_t` to destroy.
 */
void libraspdif_destroy(raspdif_handle_t* handle)
{
  if (!handle) return;

  libraspdif_stop(handle);
  bcm283x_clock_enable(clock_peripheral_pcm, false);
  memory_release_physical(&handle->memory);
  free(handle);
}

int libraspdif_set_hw_params(raspdif_handle_t* handle, const raspdif_hw_params_t* params)
{
  if (!handle || !params) return -EINVAL;

  handle->params = *params;

  double spdif_clock = params->sample_rate * 64.0 * 2.0;
  LOGD(TAG, "Calculated SPDIF clock of %g Hz for sample rate of %g Hz.", spdif_clock, params->sample_rate);

  double pll_freq_hz = rpi_is_pi4() ? 750e6 : 500e6;
  double divisor = (pll_freq_hz / spdif_clock);

  double divi = 0;
  double divf = round(4096 * modf(divisor, &divi));
  LOGD(TAG, "Calculated DIVI: %d, DIVF: %d.", (uint16_t)divi, (uint16_t)divf);

  clock_configuration_t clock_config;
  clock_config.source = clock_source_plld;
  clock_config.mash = clock_mash_filter_1_stage;
  clock_config.invert = false;
  clock_config.divi = (uint16_t)divi;
  clock_config.divf = (uint16_t)divf;

  bcm283x_clock_configure(clock_peripheral_pcm, &clock_config);
  bcm283x_clock_enable(clock_peripheral_pcm, true);

  bcm283x_pcm_reset();

  pcm_configuration_t pcm_config = {0};
  pcm_config.frame_sync.length = 1;
  pcm_config.frame_sync.invert = false;
  pcm_config.frame_sync.mode = pcm_frame_sync_master;
  pcm_config.clock.invert = false;
  pcm_config.clock.mode = pcm_clock_master;
  pcm_config.frame.tx_mode = pcm_frame_unpacked;
  pcm_config.frame.rx_mode = pcm_frame_unpacked;
  pcm_config.frame.length = 32;
  bcm283x_pcm_configure(&pcm_config);

  pcm_dma_config_t dma_config = {0};
  dma_config.tx_threshold = 32;
  dma_config.tx_panic = 16;
  bcm283x_pcm_configure_dma(true, &dma_config);

  pcm_channel_config_t tx_config;
  tx_config.width = 32;
  tx_config.position = 0;
  bcm283x_pcm_configure_transmit_channels(&tx_config, NULL);

  bcm283x_pcm_clear_fifos();

  gpio_configuration_t gpio_config;
  gpio_config.event_detect = gpio_event_detect_none;
  gpio_config.pull = gpio_pull_no_change;

  if (params->use_alt_gpio)
  {
    LOGI(TAG, "Using alternate GPIO 31");
    gpio_config.function = gpio_function_af2;
    bcm283x_gpio_configure(31, &gpio_config);
  }
  else
  {
    LOGI(TAG, "Using default GPIO 21");
    gpio_config.function = gpio_function_af0;
    bcm283x_gpio_configure(21, &gpio_config);
  }

  spdif_sample_depth_t spdif_depth;
  if (handle->params.format == raspdif_format_s24le) {
    spdif_depth = spdif_sample_depth_24;
  } else {
    spdif_depth = spdif_sample_depth_16; // Default to 16-bit for s16le
  }
  spdif_populate_channel_status(&handle->spdif_block, spdif_depth);

  return 0;
}

/**
 * @brief Fills a specified audio buffer with silent S/PDIF frames.
 * 
 * This function is used during initialization to pre-fill buffers with silence,
 * ensuring a continuous audio stream even before real audio data is provided.
 * It constructs S/PDIF subframes with zero sample data and appropriate preambles.
 *
 * @param handle A pointer to the libraspdif handle.
 * @param buffer_idx The index of the buffer to fill with silence.
 */
static void fill_buffer_with_silence(raspdif_handle_t* handle, uint8_t buffer_idx)
{
  spdif_sample_depth_t bit_depth = (handle->params.format == raspdif_format_s24le) ? spdif_sample_depth_24 : spdif_sample_depth_16;
  size_t buffer_size = sizeof(raspdif_buffer_t) + sizeof(raspdif_sample_t) * handle->buffer_params.buffer_size;
  raspdif_buffer_t* buffer = (raspdif_buffer_t*)((uint8_t*)handle->control.virtual->buffers + buffer_idx * buffer_size);

  for (int i = 0; i < handle->buffer_params.buffer_size; i++)
  {
    uint8_t frame_index = handle->written_frames % SPDIF_FRAME_COUNT;
    spdif_frame_t* frame = &handle->spdif_block.frames[frame_index];

    uint64_t code_a = spdif_build_subframe(&frame->a, frame_index == 0 ? spdif_preamble_b : spdif_preamble_m, bit_depth, 0);
    buffer->sample[i].a.msb = code_a >> 32;
    buffer->sample[i].a.lsb = code_a;

    uint64_t code_b = spdif_build_subframe(&frame->b, spdif_preamble_w, bit_depth, 0);
    buffer->sample[i].b.msb = code_b >> 32;
    buffer->sample[i].b.lsb = code_b;

    handle->written_frames++;
  }
}

int libraspdif_prepare(raspdif_handle_t* handle)
{
  if (!handle) return -EINVAL;

  handle->written_frames = 0;
  for (int i = 0; i < handle->buffer_params.buffer_count; i++)
  {
    fill_buffer_with_silence(handle, i);
  }
  handle->current_buffer_idx = 0;
  handle->is_playing = false;
  handle->pcm_on = false;
  return 0;
}

int libraspdif_start(raspdif_handle_t* handle)
{
  if (!handle) return -EINVAL;
  if (handle->is_playing) return 0;

  bcm283x_dma_enable(handle->dma_channel, true);
  bcm283x_pcm_enable(true, false);
  handle->is_playing = true;
  handle->pcm_on = true;
  return 0;
}

int libraspdif_stop(raspdif_handle_t* handle)
{
  if (!handle) return -EINVAL;
  if (!handle->is_playing) return 0;

  bcm283x_dma_enable(handle->dma_channel, false);
  bcm283x_dma_reset(handle->dma_channel);
  bcm283x_pcm_enable(false, false);
  handle->is_playing = false;
  handle->pcm_on = false;
  return 0;
}

static int32_t parse_sample(raspdif_format_t format, const uint8_t* buffer)
{
  if (format == raspdif_format_s16le)
  {
    return (int16_t)(buffer[1] << 8 | buffer[0]);
  }

  int32_t sample = buffer[0] | (buffer[1] << 8) | (buffer[2] << 16);
  if (sample & 0x800000) {
      sample |= 0xFF000000;
  }
  return sample;
}

size_t libraspdif_write(raspdif_handle_t* handle, const void* buffer, size_t frames)
{
  if (!handle) return -EINVAL;

  const uint8_t* in_buffer = (const uint8_t*)buffer;
  spdif_sample_depth_t bit_depth = (handle->params.format == raspdif_format_s24le) ? spdif_sample_depth_24 : spdif_sample_depth_16;
  int sample_size = (handle->params.format == raspdif_format_s24le) ? 3 : 2;
  const int num_channels = 2; // Stereo audio (left and right channels)
  size_t raspdif_buffer_byte_size = sizeof(raspdif_buffer_t) + sizeof(raspdif_sample_t) * handle->buffer_params.buffer_size;

  for (size_t i = 0; i < frames; i++)
  {
    uint8_t buffer_idx = (handle->written_frames / handle->buffer_params.buffer_size) % handle->buffer_params.buffer_count;
    uint16_t sample_idx = handle->written_frames % handle->buffer_params.buffer_size;

    while (bcm283x_dma_get_control_block(handle->dma_channel) == &handle->control.bus->control_blocks[buffer_idx])
    {
      LOGW(TAG, "Buffer underrun! Consider increasing buffer_size or buffer_count to prevent this.");
      // We've caught up to the DMA controller, we must wait.
      microsleep(100); // Sleep for 100 microseconds
    }

    raspdif_buffer_t* out_raspdif_buf = (raspdif_buffer_t*)((uint8_t*)handle->control.virtual->buffers + buffer_idx * raspdif_buffer_byte_size);

    int32_t sample_a = parse_sample(handle->params.format, &in_buffer[(i * num_channels) * sample_size]);
    int32_t sample_b = parse_sample(handle->params.format, &in_buffer[(i * num_channels + 1) * sample_size]);

    if (handle->params.format == raspdif_format_s24le) {
        sample_a = dither(sample_a, &handle->dither_error_a);
        sample_b = dither(sample_b, &handle->dither_error_b);
    }

    uint8_t frame_index = handle->written_frames % SPDIF_FRAME_COUNT;
    spdif_frame_t* frame = &handle->spdif_block.frames[frame_index];

    uint64_t code_a = spdif_build_subframe(&frame->a, frame_index == 0 ? spdif_preamble_b : spdif_preamble_m, bit_depth, sample_a);
    out_raspdif_buf->sample[sample_idx].a.msb = code_a >> 32;
    out_raspdif_buf->sample[sample_idx].a.lsb = code_a;

    uint64_t code_b = spdif_build_subframe(&frame->b, spdif_preamble_w, bit_depth, sample_b);
    out_raspdif_buf->sample[sample_idx].b.msb = code_b >> 32;
    out_raspdif_buf->sample[sample_idx].b.lsb = code_b;

    handle->written_frames++;
  }

  return frames;
}

size_t libraspdif_get_delay(raspdif_handle_t* handle)
{
  if (!handle || !handle->is_playing) return 0;

  const dma_control_block_t* current_cb = bcm283x_dma_get_control_block(handle->dma_channel);
  uintptr_t current_cb_addr = (uintptr_t)current_cb;
  uintptr_t first_cb_addr = (uintptr_t)handle->control.bus->control_blocks;
  
  uint32_t current_cb_idx = (current_cb_addr - first_cb_addr) / sizeof(dma_control_block_t);

  uint32_t written_buffer_idx = (handle->written_frames / handle->buffer_params.buffer_size) % handle->buffer_params.buffer_count;

  if (written_buffer_idx >= current_cb_idx)
    return (written_buffer_idx - current_cb_idx) * handle->buffer_params.buffer_size;
  else
    return (handle->buffer_params.buffer_count - (current_cb_idx - written_buffer_idx)) * handle->buffer_params.buffer_size;
}