/* Minimal implementation of a few bcm_host_* functions used by raspdif.
   This avoids needing libraspberrypi-dev on systems where it causes issues.
*/

#include "bcm_host.h"

static int bcm_host_initialized = 0;

int bcm_host_init(void) {
    if (bcm_host_initialized) {
        return 1;  // Already initialized
    }
    bcm_host_initialized = 1;
    return 1;  // Success
}

void bcm_host_deinit(void) {
    bcm_host_initialized = 0;
}

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DEFAULT_PERIPHERAL_BASE 0x7E000000UL
#define DEFAULT_PERIPHERAL_SIZE 0x01000000UL
#define DEFAULT_SDRAM_BUS_ADDR  0xC0000000UL

static void bcm_host_debug(const char* fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  fprintf(stderr, "\n");
  va_end(ap);
}

// Helper: read a file into buffer (null-terminated). Returns malloc'd buffer or NULL.
static char* read_file_str(const char* path)
{
  int fd = open(path, O_RDONLY);
  if (fd < 0)
    return NULL;

  char buf[256];
  ssize_t n = read(fd, buf, sizeof(buf) - 1);
  close(fd);
  if (n <= 0)
    return NULL;

  buf[n] = '\0';
  // trim trailing nulls/newlines
  while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\0'))
    buf[--n] = '\0';

  char* out = malloc(n + 1);
  if (!out)
    return NULL;
  memcpy(out, buf, n + 1);
  return out;
}

off_t bcm_host_get_peripheral_address(void)
{
  // Try device-tree path that contains ranges
  const char* ranges_path = "/proc/device-tree/soc/ranges";
  int fd = open(ranges_path, O_RDONLY);
  if (fd >= 0)
  {
    // The format is: 3 x 4-byte big-endian cells per entry; first cell is parent addr (bus), second is child addr, third is size.
    // We'll read the first entry's parent address (first 4 bytes) and return it.
    unsigned char buf[12];
    ssize_t r = read(fd, buf, sizeof(buf));
    close(fd);
      if (r >= 8)
      {
        // parent address in big-endian
        uint32_t parent = (buf[0] << 24) | (buf[1] << 16) | (buf[2] << 8) | buf[3];
        bcm_host_debug("bcm_host shim: peripheral parent bus address: 0x%08X", parent);
        return (off_t)parent;
      }
  }

  // Fallback: older Pi uses 0x7E000000 bus address; existing code expects BCM283X_BUS_PERIPHERAL_BASE (0x7E000000)
  return (off_t)0x7E000000UL;
}

size_t bcm_host_get_peripheral_size(void)
{
  // Some device trees provide ranges length; but simple fallback is 16MB
  const char* ranges_path = "/proc/device-tree/soc/ranges";
  int fd = open(ranges_path, O_RDONLY);
  if (fd >= 0)
  {
    unsigned char buf[12];
    ssize_t r = read(fd, buf, sizeof(buf));
    close(fd);
    if (r >= 12)
    {
      uint32_t size = (buf[8] << 24) | (buf[9] << 16) | (buf[10] << 8) | buf[11];
      bcm_host_debug("bcm_host shim: peripheral size: %u", size);
      return (size_t)size;
    }
  }

  return (size_t)DEFAULT_PERIPHERAL_SIZE;
}

uintptr_t bcm_host_get_sdram_address(void)
{
  // Attempt to read the "ranges" mapping child address which commonly gives SDRAM base
  const char* ranges_path = "/proc/device-tree/soc/ranges";
  int fd = open(ranges_path, O_RDONLY);
  if (fd >= 0)
  {
    unsigned char buf[12];
    ssize_t r = read(fd, buf, sizeof(buf));
    close(fd);
    if (r >= 12)
    {
      // child address (bytes 4..7)
      uint32_t child = (buf[4] << 24) | (buf[5] << 16) | (buf[6] << 8) | buf[7];
      bcm_host_debug("bcm_host shim: peripheral child (SDRAM bus) addr: 0x%08X", child);
      return (uintptr_t)child;
    }
  }

  // Fallback: common SDRAM bus address on Pi 3 is 0xC0000000; on Pi 4 it's 0x0 (or different).
  // We return DEFAULT_SDRAM_BUS_ADDR which matches older expectations.
  return (uintptr_t)DEFAULT_SDRAM_BUS_ADDR;
}

int bcm_host_is_model_pi4(void)
{
  // Check compatible string or model
  char* compatible = read_file_str("/proc/device-tree/compatible");
  if (compatible)
  {
    int is_pi4 = strstr(compatible, "raspberrypi,4-model") != NULL || strstr(compatible, "brcm,bcm2711") != NULL || strstr(compatible, "bcm2711") != NULL;
    free(compatible);
    return is_pi4 ? 1 : 0;
  }

  // Fallback: check /proc/cpuinfo for 'Model' identifying Pi 4
  char* cpuinfo = read_file_str("/proc/cpuinfo");
  if (cpuinfo)
  {
    int is_pi4 = strstr(cpuinfo, "Model	: Raspberry Pi 4") != NULL || strstr(cpuinfo, "BCM2711") != NULL;
    free(cpuinfo);
    return is_pi4 ? 1 : 0;
  }

  return 0;
}
