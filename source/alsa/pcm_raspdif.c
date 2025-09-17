#include <alsa/asoundlib.h>
#include <alsa/pcm_ioplug.h> // Use ioplug for hardware plugins
#include <alsa/pcm_extplug.h>
#include <alsa/pcm_external.h>
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "libraspdif.h"

// This struct holds our plugin's state.
typedef struct raspdif_plug_t
{
  snd_pcm_ioplug_t io; // The ALSA ioplug interface struct MUST be first
  raspdif_handle_t* handle;
  bool use_alt_gpio;
} raspdif_plug_t;

// All callback function signatures must now use snd_pcm_ioplug_t*
static snd_pcm_sframes_t raspdif_transfer(snd_pcm_ioplug_t* io, const snd_pcm_channel_area_t* areas, snd_pcm_uframes_t offset, snd_pcm_uframes_t size)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  // ALSA provides non-interleaved buffers, but our backend needs interleaved data.
  // We convert it here.
  int sample_bytes = snd_pcm_format_physical_width(io->format) / 8;
  char buffer[size * sample_bytes * io->channels];

  for (size_t i = 0; i < size; ++i)
  {
    for (unsigned int chn = 0; chn < io->channels; chn++)
    {
      memcpy(buffer + (i * io->channels + chn) * sample_bytes, (char*)areas[chn].addr + (offset + i) * areas[chn].step / 8, sample_bytes);
    }
  }

  return libraspdif_write(plug->handle, buffer, size);
}

static int raspdif_prepare(snd_pcm_ioplug_t* io)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  return libraspdif_prepare(plug->handle);
}

static int raspdif_start(snd_pcm_ioplug_t* io)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  return libraspdif_start(plug->handle);
}

static int raspdif_stop(snd_pcm_ioplug_t* io)

{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  return libraspdif_stop(plug->handle);
}

static int raspdif_delay(snd_pcm_ioplug_t* io, snd_pcm_sframes_t* delayp)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  *delayp = libraspdif_get_delay(plug->handle);
  return 0;
}

static int raspdif_hw_params(snd_pcm_ioplug_t* io, snd_pcm_hw_params_t* params)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  raspdif_hw_params_t raspdif_params = {0};

  unsigned int rate;
  snd_pcm_hw_params_get_rate(params, &rate, 0);
  raspdif_params.sample_rate = rate;

  snd_pcm_format_t format;
  snd_pcm_hw_params_get_format(params, &format);
  if (format == SND_PCM_FORMAT_S16_LE)
  {
    raspdif_params.format = raspdif_format_s16le;
  }
  else if (format == SND_PCM_FORMAT_S24_LE || format == SND_PCM_FORMAT_S24_3LE)
  {
    raspdif_params.format = raspdif_format_s24le;
  }
  else
  {
    SNDERR("Unsupported format");
    return -EINVAL;
  }

  raspdif_params.use_alt_gpio = plug->use_alt_gpio;

  return libraspdif_set_hw_params(plug->handle, &raspdif_params);
}

static int raspdif_hw_free(snd_pcm_ioplug_t* io)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  libraspdif_stop(plug->handle);
  return 0;
}

static int raspdif_close(snd_pcm_ioplug_t* io)
{
  raspdif_plug_t* plug = (raspdif_plug_t*)io->private_data;
  libraspdif_destroy(plug->handle);
  free(plug);
  return 0;
}

static const snd_pcm_ioplug_callback_t raspdif_callbacks = {
  .transfer = raspdif_transfer,
  .start = raspdif_start,
  .stop = raspdif_stop,
  .delay = raspdif_delay,
  .prepare = raspdif_prepare,
  .hw_params = raspdif_hw_params,
  .hw_free = raspdif_hw_free,
  .close = raspdif_close,
};

// ALSA plugin entry point for dynamic loading
__attribute__((visibility("default"))) int _snd_pcm_raspdif_open(snd_pcm_t **pcmp, const char *name, snd_pcm_stream_t stream, int mode, snd_config_t *conf)
{
  snd_config_iterator_t i, next;
  long min_buffer_size = RASPDIF_DEFAULT_BUFFER_SIZE * 2;

  raspdif_plug_t* plug = calloc(1, sizeof(raspdif_plug_t));
  if (!plug)
  {
    SNDERR("Cannot allocate");
    return -ENOMEM;
  }
  plug->use_alt_gpio = false; // Default to GPIO 21

  // The 'conf' parameter comes from the function signature
  snd_config_for_each(i, next, conf)
  {
    snd_config_t* n = snd_config_iterator_entry(i);
    const char* str;
    if (snd_config_get_id(n, &str) < 0) continue;
    if (strcmp(str, "gpio") == 0) {
      const char* val;
      snd_config_get_string(n, &val);
      if (val && (strcmp(val, "alt") == 0 || strcmp(val, "31") == 0)) {
        plug->use_alt_gpio = true;
      }
    }
  }

  raspdif_buffer_params_t buffer_params;
    buffer_params.buffer_size = RASPDIF_DEFAULT_BUFFER_SIZE;
    buffer_params.buffer_count = RASPDIF_DEFAULT_BUFFER_COUNT;
    plug->handle = libraspdif_create(&buffer_params);
  if (!plug->handle)
  {
    free(plug);
    SNDERR("Cannot create raspdif handle");
    return -ENOMEM;
  }

  plug->io.version = SND_PCM_IOPLUG_VERSION;
  plug->io.name = "Raspberry Pi S/PDIF";
  plug->io.callback = &raspdif_callbacks;
  plug->io.private_data = plug;
  plug->io.flags = SND_PCM_IOPLUG_FLAG_LISTED;

  // The 'pcmp' parameter comes from the function signature
  *pcmp = plug->io.pcm;

  snd_pcm_ioplug_set_param_minmax(&plug->io, SND_PCM_IOPLUG_HW_BUFFER_BYTES, min_buffer_size * 4, 1024 * 1024);
  snd_pcm_ioplug_set_param_list(&plug->io, SND_PCM_IOPLUG_HW_FORMAT, 3, (const unsigned int[]){SND_PCM_FORMAT_S16_LE, SND_PCM_FORMAT_S24_LE, SND_PCM_FORMAT_S24_3LE});
  snd_pcm_ioplug_set_param_minmax(&plug->io, SND_PCM_IOPLUG_HW_CHANNELS, 2, 2);
  snd_pcm_ioplug_set_param_minmax(&plug->io, SND_PCM_IOPLUG_HW_RATE, 44100, 192000);

  return 0;
}
__asm__(".symver _snd_pcm_raspdif_open, _snd_pcm_raspdif_open@ALSA_0.9");