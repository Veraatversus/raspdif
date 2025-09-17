#include <argp.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // For sleep

#include "git_version.h"
#include "libraspdif.h"
#include "log.h"
#include "utils.h"

#define TAG "MAIN"

static raspdif_handle_t* raspdif_handle = NULL;

/**
 * @brief Structure to hold parsed command-line arguments for the raspdif application.
 */
typedef struct raspdif_arguments_t
{
  const char* file;         /**< Input file path, or NULL for stdin. */
  bool verbose;             /**< Enable verbose (debug) logging. */
  bool keep_alive;          /**< Keep sending silent noise during underrun. */
  bool pcm_disable;         /**< Disable PCM during underrun. */
  double sample_rate;       /**< Audio sample rate in Hz. */
  raspdif_format_t format;  /**< Audio sample format (e.g., s16le, s24le). */
  bool use_alt_gpio;        /**< Use alternate GPIO pin (GPIO31) instead of default (GPIO21). */
  int buffer_size;          /**< Size of each audio buffer in frames. */
  int buffer_count;         /**< Number of audio buffers to use. */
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
/**
  @brief  Shuts down the raspdif application.

  Frees allocated memory and destroys the libraspdif handle.

  @param  None
  @retval None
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
  @brief  Callback function for POSIX signals.

  Handles termination signals by shutting down the raspdif application.

  @param  signal The received POSIX signal.
  @retval None
*/
static void signal_handler(int32_t signal)
{
  LOGW(TAG, "Received signal %s (%d).", strsignal(signal), signal);

  raspdif_shutdown();

  // Terminate
  exit(EXIT_SUCCESS);
}

/**
  @brief  Registers a handler for all POSIX signals that would cause termination.

  Ensures a graceful shutdown of the application upon receiving a termination signal.

  @param  None
  @retval None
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
  @brief  Initializes the raspdif application.

  Parses command-line arguments, registers signal handlers, sets logging level,
  creates the libraspdif handle, and sets hardware parameters.

  @param  argc The argument count.
  @param  argv The argument vector.
  @param  arguments Pointer to the raspdif_arguments_t structure to populate.
  @retval EXIT_SUCCESS on success, EXIT_FAILURE on failure.
*/
/**
  @brief  Initializes the raspdif application.

  Parses command-line arguments, registers signal handlers, sets logging level,
  creates the libraspdif handle, and sets hardware parameters.

  @param  argc The argument count.
  @param  argv The argument vector.
  @param  arguments Pointer to the raspdif_arguments_t structure to populate.
  @retval EXIT_SUCCESS on success, EXIT_FAILURE on failure.
*/
int initialize_raspdif(int argc, char* argv[], raspdif_arguments_t* arguments)
{
  memset(arguments, 0, sizeof(raspdif_arguments_t));

  // Set default sample rate, format and keep-alive
  arguments->sample_rate = RASPDIF_DEFAULT_SAMPLE_RATE;
  arguments->format = RASPDIF_DEFAULT_FORMAT;
  arguments->keep_alive = true;
  arguments->buffer_size = RASPDIF_DEFAULT_BUFFER_SIZE;
  arguments->buffer_count = RASPDIF_DEFAULT_BUFFER_COUNT;

  // Parse command line args
  struct argp argp = {options, parse_opt, 0, "A tool for S/PDIF output on Raspberry Pi."};
  argp_parse(&argp, argc, argv, 0, 0, arguments);

  // Register signal handlers
  register_signal_handler();

  // Increase logging level to debug if requested
  if (arguments->verbose)
    log_set_level(log_level_debug);

#ifdef TARGET_64BIT
  LOGW(TAG, "64 bit support is experimental. Please report any issues.");
#endif

  raspdif_buffer_params_t buffer_params;
  buffer_params.buffer_size = arguments->buffer_size;
  buffer_params.buffer_count = arguments->buffer_count;
  raspdif_handle = libraspdif_create(&buffer_params);
  if (!raspdif_handle)
  {
    LOGF(TAG, "Failed to create raspdif handle.");
    return EXIT_FAILURE;
  }

  raspdif_hw_params_t hw_params;
  hw_params.sample_rate = arguments->sample_rate;
  hw_params.format = arguments->format;
  hw_params.use_alt_gpio = arguments->use_alt_gpio;
  libraspdif_set_hw_params(raspdif_handle, &hw_params);

  return EXIT_SUCCESS;
}


/**
 * @brief Main entry point for the raspdif application.
 *
 * Initializes the application, parses command-line arguments, sets up signal
 * handlers, and then enters a main processing loop. The application will
 * gracefully shut down upon receiving a termination signal.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of command-line argument strings.
 * @return EXIT_SUCCESS if the application runs successfully, EXIT_FAILURE otherwise.
 */
int main(int argc, char* argv[])
{
  raspdif_arguments_t arguments;

  // Initialize the raspdif application, including argument parsing and hardware setup.
  if (initialize_raspdif(argc, argv, &arguments) != EXIT_SUCCESS)
  {
    LOGF(TAG, "Application initialization failed.");
    return EXIT_FAILURE;
  }

  // Main audio processing loop.
  // In a full implementation, this loop would:
  // 1. Read audio data from the specified input source (e.g., file, stdin).
  // 2. Process the audio data (e.g., format conversion, volume adjustment).
  // 3. Call libraspdif_write() to send the processed data to the S/PDIF output.
  // 4. Handle any errors or end-of-stream conditions.
  // The current implementation is a placeholder that keeps the application running
  // until a termination signal is received.
  while (1) {
    // This sleep prevents the CPU from busy-waiting in this placeholder loop.
    // In a real scenario, this would be replaced by active audio processing
    // and data transfer, or a more sophisticated event-driven mechanism.
    sleep(1); 
  }

  // raspdif_shutdown() is registered as a signal handler and will be called
  // automatically upon receiving a termination signal (e.g., Ctrl+C).
  // This line is theoretically unreachable in the current loop structure,
  // but kept for logical completeness if the loop were to exit naturally.
  raspdif_shutdown();

  return EXIT_SUCCESS;
}



