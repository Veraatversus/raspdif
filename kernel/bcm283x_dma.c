#include <linux/kernel.h>
#include <linux/io.h> // For readl, writel
#include <linux/dma-mapping.h> // For dma_addr_t

#include "bcm283x.h"
#include "bcm283x_dma.h"

static void __iomem *dma_base = NULL;

/**
  @brief  Initialize the DMA object at the given base address

  @param  base Base address of DMA peripheral
  @retval none
*/
void bcm283x_dma_init(void __iomem *base)
{
  dma_base = base;
}

/**
  @brief  Fetch the channel registers for the supplied channel index.

  @param  channel DMA channel number
  @retval bcm283x_dma_channel_t*
*/
static bcm283x_dma_channel_t* bcm283x_dma_get_channel(dma_channel_t channel)
{
  return (bcm283x_dma_channel_t*)(dma_base + (channel * DMA_CHANNEL_OFFSET));
}

/**
  @brief  Reset the target DMA channel

  @param  channel DMA channel number
  @retval void
*/
void bcm283x_dma_reset(dma_channel_t channel)
{
  bcm283x_dma_channel_t* handle = bcm283x_dma_get_channel(channel);

  // Reset the channel
  writel(readl(&handle->CS) | (1 << 31), &handle->CS); // Set RESET bit

  // Clear interupt and end status flags
  writel(readl(&handle->CS) | (1 << 2), &handle->CS); // Set INT bit
  writel(readl(&handle->CS) | (1 << 1), &handle->CS); // Set END bit

  // Clear error flags in debug register
  writel(readl(&handle->DEBUG) | (1 << 2), &handle->DEBUG); // Set READ_ERROR bit
  writel(readl(&handle->DEBUG) | (1 << 1), &handle->DEBUG); // Set FIFO_ERROR bit
  writel(readl(&handle->DEBUG) | (1 << 0), &handle->DEBUG); // Set READ_LAST_NOT_SET_ERROR bit
}

/**
  @brief  Set the control block for the selected DMA channel

  @param  channel DMA channel number
  @param  control_block_bus_address DMA control block bus address to set on channel
  @retval void
*/
void bcm283x_dma_set_control_block(dma_channel_t channel, dma_addr_t control_block_bus_address)
{
  bcm283x_dma_channel_t* handle = bcm283x_dma_get_channel(channel);

  writel(control_block_bus_address, &handle->CONBLK_AD);
}

/**
  @brief  Get the active control block for the selected DMA channel

  @param  channel DMA channel number
  @retval dma_addr_t - Bus address of active control block
*/
dma_addr_t bcm283x_dma_get_control_block(dma_channel_t channel)
{
  bcm283x_dma_channel_t* handle = bcm283x_dma_get_channel(channel);

  return readl(&handle->CONBLK_AD);
}

/**
  @brief  Enable/disable select DMA channel

  @param  channel DMA channel number
  @param  enable Enable the channel
  @retval void
*/
void bcm283x_dma_enable(dma_channel_t channel, bool enable)
{
  bcm283x_dma_channel_t* handle = bcm283x_dma_get_channel(channel);

  if (enable) {
    writel(readl(&handle->CS) | (1 << 0), &handle->CS); // Set ACTIVE bit
  } else {
    writel(readl(&handle->CS) & ~(1 << 0), &handle->CS); // Clear ACTIVE bit
  }
}

/**
  @brief  Test if the select DMA channel is Active/busy

  @param  channel DMA channel number
  @retval bool
*/
bool bcm283x_dma_active(dma_channel_t channel)
{
  bcm283x_dma_channel_t* handle = bcm283x_dma_get_channel(channel);

  return (readl(&handle->CS) & (1 << 0)) ? true : false; // Check ACTIVE bit
}