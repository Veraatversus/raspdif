#include <argp.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "git_version.h"
#include "libraspdif.h"
#include "log.h"
#include "utils.h"

#define TAG "MAIN"

static raspdif_handle_t* raspdif_handle = NULL;

typedef struct raspdif_arguments_t
{
  const char* file;
  bool verbose;
  bool keep_alive;
  bool pcm_disable;
  double sample_rate;
  raspdif_format_t format;
  bool use_alt_gpio;
  int buffer_size;
  int buffer_count;
} raspdif_arguments_t;

const char* argp_program_version = "raspdif " GIT_VERSION;
const char* argp_program_bug_address = "https://github.com/mill1000/raspdif/issues";
static struct argp_option options[] = {
  {"input", 'i', "INPUT_FILE", 0, "Read data from file instead of stdin."},
  {"rate", 'r', "RATE", 0, "Set audio sample rate. Default: 44.1 kHz"},
  {"format", 'f', "FORMAT", 0, "Set audio sample format to s16le or s24le. Default: s16le"},
  {"no-keep-alive", 'k', 0, 0, "Don't send silent noise during underrun."},
  {"disable-pcm-on-idle", 'd', 0, 0, "Disable PCM during underrun."},
  {"verbose", 'v', 0, 0, "Enable debug messages."},
  {"alt-gpio", 0, 0, 0, "Use alternate GPIO pin (GPIO31)."},
  {"buffer-size", 1000, "SIZE", 0, "Set the buffer size in frames."},
  {"buffer-count", 1001, "COUNT", 0, "Set the number of buffers."},
  {0},
};

/**
  @brief  Argument parser for argp

  @param  key Short argument k
  @param  arg String argument to k
  @param  state argp state variable
  @retval error_t
*/
static error_t parse_opt(int key, char* arg, struct argp_state* state)
{
  raspdif_arguments_t* arguments = state->input;

  switch (key)
  {
    case 'f':
      if (strcmp("s16le", arg) == 0)
        arguments->format = raspdif_format_s16le;
      else if (strcmp("s24le", arg) == 0)
        arguments->format = raspdif_format_s24le;
      else
      {
        LOGF(TAG, "Unrecognized format '%s'", arg);
        return EINVAL;
      }
      break;

    case 'i':
      arguments->file = arg;
      break;

    case 'r':
      arguments->sample_rate = strtod(arg, NULL);
      break;

    case 'v':
      arguments->verbose = true;
      break;

    case 'k':
      arguments->keep_alive = false;
      break;

    case 'd':
      arguments->pcm_disable = true;
      break;

    case 1000:
      arguments->buffer_size = atoi(arg);
      break;

    case 1001:
      arguments->buffer_count = atoi(arg);
      break;

    case ARGP_KEY_ARG:
      if (strcmp(arg, "--alt-gpio") == 0)
        arguments->use_alt_gpio = true;
      break;

    default:
      return ARGP_ERR_UNKNOWN;
  }

  return 0;
}

/**
  @brief  Shutdown the peripherals and free any allocated memory

  @param  none
  @retval none
*/
void raspdif_shutdown()
{
  if (raspdif_handle)
  {
    libraspdif_destroy(raspdif_handle);
    raspdif_handle = NULL;
  }
}

/**
  @brief  Parse and sign extend the sample of the specified format

  @param  format Sample format to parse
  @param  buffer Buffer containing raw sample bytes
  @retval int32_t - Sign extended sample
*/

/**
  @brief  Callback function for POSIX signals

  @param  signal Received POSIX signal
  @retval none
*/
static void signal_handler(int32_t signal)
{
  LOGW(TAG, "Received signal %s (%d).", strsignal(signal), signal);

  raspdif_shutdown();

  // Terminate
  exit(EXIT_SUCCESS);
}

/**
  @brief  Register a handler for all POSIX signals
          that would cause termination

  @param  none
  @retval none
*/
void register_signal_handler()
{
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));

  sa.sa_handler = &signal_handler;

  // Register fatal signal handlers
  sigaction(SIGHUP, &sa, NULL);
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGQUIT, &sa, NULL);
  sigaction(SIGILL, &sa, NULL);
  sigaction(SIGABRT, &sa, NULL);
  sigaction(SIGFPE, &sa, NULL);
  sigaction(SIGSEGV, &sa, NULL);
  sigaction(SIGPIPE, &sa, NULL);
  sigaction(SIGALRM, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);
  sigaction(SIGBUS, &sa, NULL);
}

/**
  @brief  Main entry point

  @param  argc
  @param  argv
  @retval none
*/
int main(int argc, char* argv[])
{
  raspdif_arguments_t arguments;
  memset(&arguments, 0, sizeof(raspdif_arguments_t));

  // Set default sample rate, format and keep-alive
  arguments.sample_rate = RASPDIF_DEFAULT_SAMPLE_RATE;
  arguments.format = RASPDIF_DEFAULT_FORMAT;
  arguments.keep_alive = true;
  arguments.buffer_size = RASPDIF_DEFAULT_BUFFER_SIZE;
  arguments.buffer_count = RASPDIF_DEFAULT_BUFFER_COUNT;

  // Parse command line args
  struct argp argp = {options, parse_opt, 0, "A tool for S/PDIF output on Raspberry Pi."};
  argp_parse(&argp, argc, argv, 0, 0, &arguments);

  // Register signal handlers
  register_signal_handler();

  // Increase logging level to debug if requested
  if (arguments.verbose)
    log_set_level(log_level_debug);

#ifdef TARGET_64BIT
  LOGW(TAG, "64 bit support is experimental. Please report any issues.");
#endif

  raspdif_buffer_params_t buffer_params;
  buffer_params.buffer_size = arguments.buffer_size;
  buffer_params.buffer_count = arguments.buffer_count;
  raspdif_handle = libraspdif_create(&buffer_params);
  if (!raspdif_handle)
  {
    LOGF(TAG, "Failed to create raspdif handle.");
    return EXIT_FAILURE;
  }

  raspdif_hw_params_t hw_params;
  hw_params.sample_rate = arguments.sample_rate;
  hw_params.format = arguments.format;
  hw_params.use_alt_gpio = arguments.use_alt_gpio;
  libraspdif_set_hw_params(raspdif_handle, &hw_params);

  // Open the target file or stdin
  FILE* file = NULL;
  if (arguments.file)
    file = fopen(arguments.file, "r+b"); // Open with writing to prevent EOF when FIFO is empty
  else
    file = freopen(NULL, "rb", stdin);

  // Failed to open file
  if (file == NULL)
    LOGF(TAG, "Unable to open file. Error: %s.", strerror(errno));

  LOGI(TAG, "Estimated latency: %g seconds.", (arguments.buffer_count - 1) * (arguments.buffer_size / arguments.sample_rate));
  LOGI(TAG, "Waiting for data...");

  libraspdif_prepare(raspdif_handle);

  LOGI(TAG, "Transmitting...");

  libraspdif_start(raspdif_handle);

  // Set stndin to nonblocking
  fcntl(fileno(file), F_SETFL, O_NONBLOCK);

  size_t sample_bytes = (arguments.format == raspdif_format_s24le) ? 3 : 2;
  size_t channels = 2;
  size_t frame_bytes = sample_bytes * channels;
  size_t read_size = 256; // Read 256 frames at a time
  uint8_t* buffer = malloc(read_size * frame_bytes);

  // Read file until EOS. Note: files opened in r+ will not emit EOF
  while (!feof(file))
  {
    size_t frames_read = fread(buffer, frame_bytes, read_size, file);

    if (frames_read > 0)
    {
      size_t frames_written = 0;
      while (frames_written < frames_read)
      {
        frames_written += libraspdif_write(raspdif_handle, buffer + (frames_written * frame_bytes), frames_read - frames_written);
      }
    }
    else if (!feof(file)) // Nothing read, but not EOF -> underrun or waiting for data
    {
      LOGD(TAG, "Buffer underrun.");

      // Wait for file to be readable
      struct pollfd poll_list;
      poll_list.fd = fileno(file);
      poll_list.events = POLLIN;
      poll(&poll_list, 1, -1);
      LOGD(TAG, "Data available.");
    }
  }

  free(buffer);

  // Wait for buffers to drain
  microsleep(1e6 * (arguments.buffer_size * arguments.buffer_count / arguments.sample_rate));

  // Shutdown in a safe manner
  LOGI(TAG, "Playback finished. Shutting down.");
  raspdif_shutdown();

  return 0;
}
