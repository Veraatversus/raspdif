
#ifndef RPI_INFO_H
#define RPI_INFO_H

#include <stdint.h>

uint32_t get_rpi_revision();
int is_pi4();
uint32_t get_peripheral_base();
uint32_t get_peripheral_size();
uint32_t get_sdram_bus_address();

#endif // RPI_INFO_H
