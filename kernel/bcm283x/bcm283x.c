#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/delay.h> // For udelay

#include "rpi_info_mod.h"
#include "bcm283x.h"
#include "bcm283x_clock.h"
#include "bcm283x_dma.h"
#include "bcm283x_gpio.h"
#include "bcm283x_pcm.h"

static void __iomem *bcm283x_base = NULL;

/**
  @brief  Initialize BCM283X peripheral modules

  @param  none
  @retval none
*/
void bcm283x_init(void)
{
  u32 physical_base;
  u32 length;

  // Don't initialize twice
  if (bcm283x_base != NULL)
  {
    pr_warn("BCM283X: Already initialized.\n");
    return;
  }

  // Fetch physical address and length of peripherals for our system
  physical_base = get_peripheral_base();
  length = get_peripheral_size();

  // Map to virtual memory
  bcm283x_base = ioremap(physical_base, length);
  if (bcm283x_base == NULL)
  {
    pr_err("BCM283X: Failed to map physical memory.\n");
    return;
  }

  // Initialize modules at their base addresses
  bcm283x_clock_init(bcm283x_base + CLOCK_BASE_OFFSET);
  bcm283x_gpio_init(bcm283x_base + GPIO_BASE_OFFSET);
  bcm283x_dma_init(bcm283x_base + DMA_BASE_OFFSET);
  bcm283x_pcm_init(bcm283x_base + PCM_BASE_OFFSET);
}

/**
  @brief  Delay for the target number of microseconds.
          Primarily a helper function to prevent peripheral drivers
          from directly calling POSIX functions

  @param  microseconds Delay time in microseconds
  @retval none
*/
void bcm283x_delay_microseconds(u32 microseconds)
{
  udelay(microseconds);
}
