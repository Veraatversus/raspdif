#ifndef __BCM283X_PCM_KERNEL__
#define __BCM283X_PCM_KERNEL__

#include <linux/types.h>
#include <linux/io.h> // For __iomem
#include <linux/bitfield.h> // For FIELD_GET, FIELD_PREP

/**
  @brief  Internal structures, types and constants
*/

#define PCM_BASE_OFFSET (0x00203000)

typedef enum
{
  PCM_THRESHOLD_0 = 0,
  PCM_THRESHOLD_1 = 1,
  PCM_THRESHOLD_2 = 2,
  PCM_THRESHOLD_3 = 3,
} PCM_THRESHOLD;

typedef struct
{
  u32 EN         : 1;
  u32 RXON       : 1;
  u32 TXON       : 1;
  u32 TXCLR      : 1;
  u32 RXCLR      : 1;
  u32 TXTHR      : 2;
  u32 RXTHR      : 2;
  u32 DMAEN      : 1;
  u32 _reserved  : 3;
  u32 TXSYNC     : 1;
  u32 RXSYNC     : 1;
  u32 TXERR      : 1;
  u32 RXERR      : 1;
  u32 TXW        : 1;
  u32 RXR        : 1;
  u32 TXD        : 1;
  u32 RXD        : 1;
  u32 TXE        : 1;
  u32 RXF        : 1;
  u32 RXSEX      : 1;
  u32 SYNC       : 1;
  u32 STBY       : 1;
  u32 _reserved2 : 6;
} pcm_control_status_t;

typedef struct
{
  u32 FSLEN     : 10;
  u32 FLEN      : 10;
  u32 FSI       : 1;
  u32 FSM       : 1;
  u32 CLKI      : 1;
  u32 CLKM      : 1;
  u32 FTXP      : 1;
  u32 FRXP      : 1;
  u32 PDME      : 1;
  u32 PDMN      : 1;
  u32 CLK_DIS   : 1;
  u32 _reserved : 3;
} pcm_mode_t;

typedef struct
{
  u32 CH2WID : 4;
  u32 CH2POS : 10;
  u32 CH2EN  : 1;
  u32 CH2WEX : 1;
  u32 CH1WID : 4;
  u32 CH1POS : 10;
  u32 CH1EN  : 1;
  u32 CH1WEX : 1;
} pcm_tx_rx_config_t;

typedef pcm_tx_rx_config_t pcm_tx_config_t;
typedef pcm_tx_rx_config_t pcm_rx_config_t;

typedef struct
{
  u32 RX         : 7;
  u32 _reserved  : 1;
  u32 TX         : 7;
  u32 _reserved2 : 1;
  u32 RX_PANIC   : 7;
  u32 _reserved3 : 1;
  u32 TX_PANIC   : 7;
  u32 _reserved4 : 1;
} pcm_dma_request_t;

typedef struct
{
  u32 TXW       : 1;
  u32 RXR       : 1;
  u32 TXERR     : 1;
  u32 RXERR     : 1;
  u32 _reserved : 28;
} pcm_interrupt_enable_t;

typedef pcm_interrupt_enable_t pcm_interrupt_status_t;

typedef struct
{
  u32 EN          : 1;
  u32 CLR         : 1;
  u32 FLUSH       : 1;
  u32 _reserved   : 1;
  u32 RXLEVEL     : 6;
  u32 FLUSHED     : 6;
  u32 RXFIFOLEVEL : 6;
  u32 _reserved2  : 10;
} pcm_gray_control_t;

typedef struct
{
  __iomem pcm_control_status_t CS_A;
  __iomem u32 FIFO_A;
  __iomem pcm_mode_t MODE_A;
  __iomem pcm_rx_config_t RXC_A;
  __iomem pcm_tx_config_t TXC_A;
  __iomem pcm_dma_request_t DREQ_A;
  __iomem pcm_interrupt_enable_t INTEN_A;
  __iomem pcm_interrupt_status_t INTSTC_A;
  __iomem pcm_gray_control_t GRAY;
} bcm283x_pcm_t;

/**
  @brief  External structures, types and interfaces.
*/

typedef enum pcm_frame_sync_mode_t
{
  pcm_frame_sync_master,
  pcm_frame_sync_slave,
} pcm_frame_sync_mode_t;

typedef enum pcm_clock_mode_t
{
  pcm_clock_master,
  pcm_clock_slave,
} pcm_clock_mode_t;

typedef enum pcm_frame_mode_t
{
  pcm_frame_unpacked,
  pcm_frame_packed,
} pcm_frame_mode_t;

typedef struct pcm_channel_config_t
{
  u8 width;
  u8 position;
} pcm_channel_config_t;

typedef struct pcm_dma_config_t
{
  u8 tx_threshold;
  u8 rx_threshold;
  u8 tx_panic;
  u8 rx_panic;
} pcm_dma_config_t;

typedef enum pcm_fifo_threshold_t
{
  // TX thresholds
  pcm_tx_threshold_empty = PCM_THRESHOLD_0,
  pcm_tx_threshold_one_third = PCM_THRESHOLD_1, // Unknown, assuming 1/4 or 1/3
  pcm_tx_threshold_two_third = PCM_THRESHOLD_2, // Unknown assuming 3/4 or 2/3
  pcm_tx_threshold_full = PCM_THRESHOLD_3,      // Technically full except for 1 sample

  // RX thresholds
  pcm_rx_threshold_empty = PCM_THRESHOLD_0,     // Technically empty except for 1 sample
  pcm_rx_threshold_one_third = PCM_THRESHOLD_1, // Unknown, assuming 1/4 or 1/3
  pcm_rx_threshold_two_third = PCM_THRESHOLD_2, // Unknown assuming 3/4 or 2/3
  pcm_rx_threshold_full = PCM_THRESHOLD_3,
} pcm_fifo_threshold_t;

typedef struct pcm_configuration_t
{
  // Frame sync control
  struct
  {
    u16 length;
    bool invert;
    pcm_frame_sync_mode_t mode;
  } frame_sync;
  // Clock control
  struct
  {
    bool invert;
    pcm_clock_mode_t mode;
  } clock;
  // Frame format control
  struct
  {
    pcm_frame_mode_t tx_mode;
    pcm_frame_mode_t rx_mode;
    u16 length;
  } frame;
  // FIFO levels
  struct
  {
    pcm_fifo_threshold_t tx_threshold;
    pcm_fifo_threshold_t rx_threshold;
  } fifo;
} pcm_configuration_t;

void bcm283x_pcm_init(void __iomem *base);
void bcm283x_pcm_reset(void);
void bcm283x_pcm_clear_fifos(void);
void bcm283x_pcm_configure(const pcm_configuration_t* config);
void bcm283x_pcm_configure_transmit_channels(const pcm_channel_config_t* channel1, const pcm_channel_config_t* channel2);
void bcm283x_pcm_configure_dma(bool enable, const pcm_dma_config_t* config);
void bcm283x_pcm_enable(bool transmit, bool receive);

#endif // __BCM283X_PCM_KERNEL__
