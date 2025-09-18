// Minimal bcm_host shim for raspdif to avoid depending on libraspberrypi-dev
#ifndef BCM_HOST_SHIM_H
#define BCM_HOST_SHIM_H

#include <stdint.h>
#include <sys/types.h>

// Initialize BCM host interface
int bcm_host_init(void);

// Clean up BCM host interface
void bcm_host_deinit(void);

// Return the physical base address of peripherals (bus address)
off_t bcm_host_get_peripheral_address(void);

// Return the size (length) of peripheral address space to map
size_t bcm_host_get_peripheral_size(void);

// Return SDRAM bus address offset (used to convert bus->physical)
uintptr_t bcm_host_get_sdram_address(void);

// Return true if running on Raspberry Pi 4
int bcm_host_is_model_pi4(void);

#endif
