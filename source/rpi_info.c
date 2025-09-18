
#include "rpi_info.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

static uint32_t rpi_revision = 0;

static void init_rpi_revision() {
    if (rpi_revision != 0) {
        return;
    }

    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (fp == NULL) {
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "Revision") != NULL) {
            char *p = strchr(line, ':');
            if (p != NULL) {
                p++;
                while (isspace(*p)) {
                    p++;
                }
                rpi_revision = strtoul(p, NULL, 16);
                break;
            }
        }
    }

    fclose(fp);
}

uint32_t get_rpi_revision() {
    init_rpi_revision();
    return rpi_revision;
}

int is_pi4() {
    init_rpi_revision();
    // New style revision codes
    if (rpi_revision & (1 << 23)) {
        return ((rpi_revision >> 12) & 0xFF) == 0x11;
    }
    return 0;
}

uint32_t get_peripheral_base() {
    init_rpi_revision();
    if (is_pi4()) {
        return 0xFE000000;
    }

    // Check for Pi 2/3
    if (rpi_revision & (1 << 23)) {
        int model = (rpi_revision >> 4) & 0xFF;
        if (model >= 0x9 && model <= 0x10) { // Pi2, Pi3, CM3
             return 0x3F000000;
        }
    }
    
    // Pi 1 or Zero
    return 0x20000000;
}

static unsigned int get_dt_ranges(const char *filename, int offset)
{
   unsigned int address = 0;
   FILE *fp = fopen(filename, "rb");
   if (fp)
   {
      fseek(fp, offset * 4, SEEK_SET);
      unsigned char buf[4];
      if (fread(buf, 1, sizeof(buf), fp) == sizeof(buf))
      {
         address = buf[0] << 24 | buf[1] << 16 | buf[2] << 8 | buf[3] << 0;
      }
      fclose(fp);
   }
   return address;
}

uint32_t get_peripheral_size() {
   unsigned int size = 0;
#ifdef __aarch64__
   size = get_dt_ranges("/proc/device-tree/soc/ranges", 2);
#else
   size = get_dt_ranges("/proc/device-tree/soc/ranges", 1);
#endif
   if (size == 0)
      size = is_pi4() ? 0x1000000 : 0x1000000;

   return size;
}

uint32_t get_sdram_bus_address() {
    init_rpi_revision();
    if (is_pi4()) {
        return 0xC0000000;
    }
    if (rpi_revision & (1 << 23)) {
        return 0xC0000000;
    }
    return 0x40000000;
}
