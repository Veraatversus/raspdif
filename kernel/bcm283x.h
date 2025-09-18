#ifndef __BCM283X_KERNEL__
#define __BCM283X_KERNEL__

#include <linux/types.h> // For u32, etc.
#include <linux/io.h> // For __iomem

// Global pointer to the BCM283x base address
extern void __iomem *bcm283x_base_addr;

// Function prototypes
void bcm283x_init(void __iomem *base);
void bcm283x_delay_microseconds(u32 microseconds);

// Include other BCM283x headers
#include "bcm283x_clock.h"
#include "bcm283x_dma.h"
#include "bcm283x_gpio.h"
// #include "bcm283x_mailbox.h" // Mailbox is handled by kernel API
#include "bcm283x_pcm.h"

#endif // __BCM283X_KERNEL__