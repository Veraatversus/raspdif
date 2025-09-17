#ifndef __RPI_HARDWARE__
#define __RPI_HARDWARE__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h> // Für off_t

off_t rpi_get_peripheral_address(void);
size_t rpi_get_peripheral_size(void);
uint32_t rpi_get_sdram_address(void);
bool rpi_is_pi4(void);

#endif
