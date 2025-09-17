#ifndef __LIBRASPDIF__
#define __LIBRASPDIF__

#include <stdbool.h> // bool
#include <stddef.h>

#include "raspdif.h"

typedef struct raspdif_handle_s raspdif_handle_t;

typedef struct
{
  double sample_rate;
  raspdif_format_t format;
  bool use_alt_gpio;
} raspdif_hw_params_t;

/**
 * @brief Creates a new raspdif instance.
 * @return A handle to the new instance, or NULL on failure.
 */
raspdif_handle_t* libraspdif_create(const raspdif_buffer_params_t* params);

/**
 * @brief Destroys a raspdif instance and releases all resources.
 * @param handle The handle to the instance.
 */
void libraspdif_destroy(raspdif_handle_t* handle);

int libraspdif_set_hw_params(raspdif_handle_t* handle, const raspdif_hw_params_t* params);
int libraspdif_prepare(raspdif_handle_t* handle);
int libraspdif_start(raspdif_handle_t* handle);
int libraspdif_stop(raspdif_handle_t* handle);
size_t libraspdif_write(raspdif_handle_t* handle, const void* buffer, size_t frames);
size_t libraspdif_get_delay(raspdif_handle_t* handle);

#endif
