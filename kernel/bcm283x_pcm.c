#include <linux/kernel.h>
#include <linux/io.h> // For readl, writel
#include <linux/delay.h> // For udelay

#include "bcm283x.h"
#include "bcm283x_pcm.h"

static void __iomem *pcm_base = NULL;

/**
  @brief  Initialize the PCM object at the given base address

  @param  base Base address of PCM peripheral
  @retval none
*/
void bcm283x_pcm_init(void __iomem *base)
{
  pcm_base = base;
}

/**
  @brief  Use the PCM sync bit to ensure at least 2 PCM clocks have passed

  @param  none
  @retval none
*/
static void bcm283x_pcm_sync(void)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  // SYNC bit takes 2 PCM clocks for written value to be echoed back
  // We don't necessarily know the value of SYNC so toggle it to ensure at least
  // 2 PCM clocks of delay
  writel(readl(&pcm_reg->CS_A) & ~(1 << 24), &pcm_reg->CS_A); // Clear SYNC bit
  while ((readl(&pcm_reg->CS_A) & (1 << 24)) != 0)
  {
  }

  writel(readl(&pcm_reg->CS_A) | (1 << 24), &pcm_reg->CS_A); // Set SYNC bit
  while ((readl(&pcm_reg->CS_A) & (1 << 24)) != (1 << 24))
  {
  }
}

/**
  @brief  Reset the PCM peripheral

  @param  none
  @retval none
*/
void bcm283x_pcm_reset(void)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  // No true reset in block, set registers according to datasheet

  // Disable entire block
  writel(readl(&pcm_reg->CS_A) & ~(1 << 0), &pcm_reg->CS_A); // Clear EN bit

  udelay(10);

  // Set entire regster to 0
  writel(0, &pcm_reg->CS_A);

  // Clear FIFO
  writel(readl(&pcm_reg->CS_A) | (1 << 3), &pcm_reg->CS_A); // Set TXCLR bit
  writel(readl(&pcm_reg->CS_A) | (1 << 4), &pcm_reg->CS_A); // Set RXCLR bit

  // Clear error flags
  writel(readl(&pcm_reg->CS_A) | (1 << 14), &pcm_reg->CS_A); // Set TXERR bit
  writel(readl(&pcm_reg->CS_A) | (1 << 15), &pcm_reg->CS_A); // Set RXERR bit

  // Reset mode register
  writel(0, &pcm_reg->MODE_A);

  // Reset channel registers
  writel(0, &pcm_reg->RXC_A);
  writel(0, &pcm_reg->TXC_A);

  // Reset DMA register
  // Default values from datasheet
  writel((0x10 << 24) | (0x30 << 16) | (0x30 << 8) | 0x20, &pcm_reg->DREQ_A);

  // Reset interrupt registers
  writel(0, &pcm_reg->INTEN_A);
  writel(0, &pcm_reg->INTSTC_A);

  // Reset GRAY
  writel(0, &pcm_reg->GRAY);
}

/**
  @brief  Clear the PCM FIFOs

  @param  none
  @retval none
*/
void bcm283x_pcm_clear_fifos(void)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  writel(readl(&pcm_reg->CS_A) | (1 << 3), &pcm_reg->CS_A); // Set TXCLR bit
  writel(readl(&pcm_reg->CS_A) | (1 << 4), &pcm_reg->CS_A); // Set RXCLR bit

  bcm283x_pcm_sync();
}

/**
  @brief  Configure the PCM DMA settings

  @param  enable Enable DMA requests from the PCM peripheral
  @param  config PCM DMA configuration for TX & RX
  @retval none
*/
void bcm283x_pcm_configure_dma(bool enable, const pcm_dma_config_t* config)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  // Ensure values are within bounds of FIFO
  // assert(config->tx_threshold <= 64);
  // assert(config->rx_threshold <= 64);
  // assert(config->tx_panic <= 64);
  // assert(config->rx_panic <= 64);

  if (enable) {
    writel(readl(&pcm_reg->CS_A) | (1 << 9), &pcm_reg->CS_A); // Set DMAEN bit
  } else {
    writel(readl(&pcm_reg->CS_A) & ~(1 << 9), &pcm_reg->CS_A); // Clear DMAEN bit
  }

  u32 dreq_val = readl(&pcm_reg->DREQ_A);
  dreq_val &= ~((0x7F << 8) | (0x7F << 0) | (0x7F << 24) | (0x7F << 16)); // Clear existing values

  dreq_val |= (config->tx_panic << 24);
  dreq_val |= (config->tx_threshold << 8);
  dreq_val |= (config->rx_panic << 16);
  dreq_val |= (config->rx_threshold << 0);

  writel(dreq_val, &pcm_reg->DREQ_A);
}

/**
  @brief  Configure PCM channels in the target register

  @param  reg Channel configuration register
  @param  channel1 Channel 1 configuration. NULL to disable.
  @param  channel2 Channel 2 configuration. NULL to disable.\n
  @retval void
*/
static void bcm283x_pcm_configure_channels(void __iomem *reg_addr, const pcm_channel_config_t* channel1, const pcm_channel_config_t* channel2)
{
  u32 reg_val = 0;

  if (channel1 != NULL)
  {
    reg_val |= (1 << 15); // CH1EN
    reg_val |= (channel1->position << 5); // CH1POS
    reg_val |= ((channel1->width - 8) & 0xF); // CH1WID
    if (channel1->width >= 24) {
      reg_val |= (1 << 4); // CH1WEX
    }
  }

  if (channel2 != NULL)
  {
    reg_val |= (1 << 31); // CH2EN
    reg_val |= (channel2->position << 21); // CH2POS
    reg_val |= ((channel2->width - 8) & 0xF) << 16; // CH2WID
    if (channel2->width >= 24) {
      reg_val |= (1 << 20); // CH2WEX
    }
  }
  writel(reg_val, reg_addr);
}

/**
  @brief  Configure PCM transmit channels

  @param  channel1 Channel 1 configuration. NULL to disable.
  @param  channel2 Channel 2 configuration. NULL to disable.
  @retval void
*/
void bcm283x_pcm_configure_transmit_channels(const pcm_channel_config_t* channel1, const pcm_channel_config_t* channel2)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;
  bcm283x_pcm_configure_channels(&pcm_reg->TXC_A, channel1, channel2);
}

/**
  @brief  Configure PCM receive channels

  @param  channel1 Channel 1 configuration. NULL to disable.
  @param  channel2 Channel 2 configuration. NULL to disable.
  @retval void
*/
void bcm283x_pcm_configure_receive_channels(const pcm_channel_config_t* channel1, const pcm_channel_config_t* channel2)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;
  bcm283x_pcm_configure_channels(&pcm_reg->RXC_A, channel1, channel2);
}

/**
  @brief  Configure the PCM mode register according to the provided configuration

  @param  config PCM configuration to set
  @retval void
*/
static void bcm283x_pcm_configure_mode(const pcm_configuration_t* config)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;
  u32 mode_val = 0;

  // Set frame length
  mode_val |= ((config->frame.length - 1) & 0x3FF); // FLEN

  // Configure frame sync
  mode_val |= ((config->frame_sync.length & 0x3FF) << 10); // FSLEN
  if (config->frame_sync.invert) {
    mode_val |= (1 << 20); // FSI
  }
  if (config->frame_sync.mode == pcm_frame_sync_slave) {
    mode_val |= (1 << 21); // FSM
  }

  // Configure clock
  if (config->clock.invert) {
    mode_val |= (1 << 22); // CLKI
  }
  if (config->clock.mode == pcm_clock_slave) {
    mode_val |= (1 << 23); // CLKM
  }

  // Configure frame format
  if (config->frame.tx_mode == pcm_frame_packed) {
    mode_val |= (1 << 24); // FTXP
  }
  if (config->frame.rx_mode == pcm_frame_packed) {
    mode_val |= (1 << 25); // FRXP
  }

  // Disable PDM mode
  mode_val &= ~((1 << 26) | (1 << 27)); // PDME, PDMN

  // Enable PCM clock
  mode_val &= ~(1 << 28); // CLK_DIS

  writel(mode_val, &pcm_reg->MODE_A);
}

/**
  @brief  Configure PCM peripheral

  @param  config PCM configuration to set
  @retval void
*/
void bcm283x_pcm_configure(const pcm_configuration_t* config)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  // Enable clock to block
  writel(readl(&pcm_reg->CS_A) | (1 << 0), &pcm_reg->CS_A); // Set EN bit

  // Disable standby if implemented
  writel(readl(&pcm_reg->CS_A) | (1 << 25), &pcm_reg->CS_A); // Set STBY bit

  // Make block inactive during config
  writel(readl(&pcm_reg->CS_A) & ~(1 << 1), &pcm_reg->CS_A); // Clear RXON bit
  writel(readl(&pcm_reg->CS_A) & ~(1 << 2), &pcm_reg->CS_A); // Clear TXON bit

  udelay(10);

  // Configure the mode register
  bcm283x_pcm_configure_mode(config);

  // Configure FIFO thresholds for setting TXW and RXW bits
  u32 cs_val = readl(&pcm_reg->CS_A);
  cs_val &= ~((0x3 << 5) | (0x3 << 7)); // Clear TXTHR and RXTHR
  cs_val |= (config->fifo.tx_threshold << 5);
  cs_val |= (config->fifo.rx_threshold << 7);
  writel(cs_val, &pcm_reg->CS_A);

  udelay(10);
}

/**
  @brief  Enable the PCM interface

  @param  transmit Enable the TX interface
  @param  receive Enable the RX interface
  @retval void
*/
void bcm283x_pcm_enable(bool transmit, bool receive)
{
  bcm283x_pcm_t* pcm_reg = (bcm283x_pcm_t*)pcm_base;

  u32 cs_val = readl(&pcm_reg->CS_A);
  cs_val |= (1 << 0); // Set EN bit

  if (transmit) {
    cs_val |= (1 << 2); // Set TXON bit
  } else {
    cs_val &= ~(1 << 2); // Clear TXON bit
  }

  if (receive) {
    cs_val |= (1 << 1); // Set RXON bit
  } else {
    cs_val &= ~(1 << 1); // Clear RXON bit
  }
  writel(cs_val, &pcm_reg->CS_A);
}