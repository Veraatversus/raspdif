#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "log.h"
#include "rpi_hardware.h"

#define TAG "RPI_HW"

// Swap byte order for big-endian data from the device tree
static uint32_t swap_endian(uint32_t val)
{
  return ((val << 24)) | ((val << 8) & 0x00ff0000) | ((val >> 8) & 0x0000ff00) | ((val >> 24));
}

bool rpi_is_pi4(void)
{
  static int is_pi4 = -1; // -1: un-checked, 0: no, 1: yes
  if (is_pi4 != -1)
  {
    return (bool)is_pi4;
  }

  char compatible[128];
  FILE* fp = fopen("/proc/device-tree/compatible", "r");
  if (!fp)
  {
    is_pi4 = 0;
    return false;
  }
  fgets(compatible, sizeof(compatible), fp);
  fclose(fp);
  is_pi4 = (strstr(compatible, "bcm2711") != NULL);
  return (bool)is_pi4;
}

static uint32_t get_dt_peripheral_base(void)
{
  FILE* fp = fopen("/proc/device-tree/soc/ranges", "rb");
  if (!fp)
  {
    LOGW(TAG, "Failed to open /proc/device-tree/soc/ranges. Trying legacy detection.");
    return 0;
  }

  fseek(fp, 4, SEEK_SET);
  uint32_t base;
  if (fread(&base, sizeof(base), 1, fp) != 1)
  {
    LOGW(TAG, "Failed to read from /proc/device-tree/soc/ranges.");
    fclose(fp);
    return 0;
  }
  fclose(fp);

  return swap_endian(base);
}

off_t rpi_get_peripheral_address(void)
{
  uint32_t base = get_dt_peripheral_base();
  if (base != 0)
  {
    return base;
  }

  // Fallback für sehr alte Kernel ohne Device Tree Info
  if (rpi_is_pi4())
  {
    return 0xFE000000; // Pi 4
  }
  else
  {
    return 0x3F000000; // Pi 2, 3
  }
}

size_t rpi_get_peripheral_size(void)
{
  return 0x01000000; // 16MB
}

uint32_t rpi_get_sdram_address(void)
{
  if (rpi_is_pi4())
  {
    return 0xC0000000; // Pi 4
  }

  // For Pi 2/3 it's 0xC0000000, for Pi 1 it's 0x40000000.
  // As this project will likely run on newer Pis, 0xC0000000 is a safe assumption.
  // Most userland addresses are bus addresses anyway.
  return 0xC0000000;
}
