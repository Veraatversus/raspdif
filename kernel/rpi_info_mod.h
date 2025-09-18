#ifndef RPI_INFO_MOD_H
#define RPI_INFO_MOD_H

#include <linux/types.h>

u32 get_rpi_revision(void);
int is_pi4(void);
u32 get_peripheral_base(void);
u32 get_peripheral_size(void);
u32 get_sdram_bus_address(void);

#endif // RPI_INFO_MOD_H
