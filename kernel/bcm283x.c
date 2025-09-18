#include <linux/kernel.h>
#include <linux/io.h> // For readl, writel
#include <linux/delay.h> // For udelay

#include "rpi_info_mod.h"
#include "bcm283x.h"
#include "bcm283x_clock.h"
#include "bcm283x_dma.h"
#include "bcm283x_gpio.h"
#include "bcm283x_pcm.h"

/**
  @brief  Initialize BCM283X peripheral modules

  @param  base Base address of PCM peripheral
  @retval none
*/
void bcm283x_init(void __iomem *base)
{
  // Don't initialize twice
  if (bcm283x_base_addr != NULL)
  {
    pr_warn("BCM283X: Already initialized.\n");
    return;
  }

  // Fetch physical address and length of peripherals for our system
  u32 physical_base = get_peripheral_base();
  u32 length = get_peripheral_size();

  // Map to virtual memory
  bcm283x_base_addr = ioremap(physical_base, length);
  if (bcm283x_base_addr == NULL)
  {
    pr_err("BCM283X: Failed to map physical memory.\n");
    return;
  }

  // Initialize modules at their base addresses
  bcm283x_clock_init(bcm283x_base_addr + CLOCK_BASE_OFFSET);
  bcm283x_gpio_init(bcm283x_base_addr + GPIO_BASE_OFFSET);
  bcm283x_dma_init(bcm283x_base_addr + DMA_BASE_OFFSET);
  bcm283x_pcm_init(bcm283x_base_addr + PCM_BASE_OFFSET);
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
