#ifndef __BCM283X_DMA_KERNEL__
#define __BCM283X_DMA_KERNEL__

#include <linux/types.h>
#include <linux/io.h> // For __iomem

/**
  @brief  Internal structures, types and constants
*/

#define DMA_BASE_OFFSET       (0x00007000)
#define DMA_CHANNEL_OFFSET    (0x100)
#define DMA_INT_STATUS_OFFSET (0xFE0)
#define DMA_ENABLE_OFFSET     (0xFF0)

typedef struct
{
  u32 ACTIVE                         : 1;
  u32 END                            : 1;
  u32 INT                            : 1;
  u32 DREQ                           : 1;
  u32 PAUSED                         : 1;
  u32 DREQ_STOPS_DMA                 : 1;
  u32 WAITING_FOR_OUTSTANDING_WRITES : 1;
  u32 _reserved                      : 1;
  u32 ERROR                          : 1;
  u32 _reserved2                     : 7;
  u32 PRIORITY                       : 4;
  u32 PANIC_PRIORITY                 : 4;
  u32 _reserved3                     : 4;
  u32 WAIT_FOR_OUSTANDING_WRITES     : 1;
  u32 DISDEBUG                       : 1;
  u32 ABORT                          : 1;
  u32 RESET                          : 1;
} dma_control_status_t;

typedef struct
{
  u32 INTEN          : 1;
  u32 TDMODE         : 1;
  u32 _reserved      : 1;
  u32 WAIT_RESP      : 1;
  u32 DEST_INC       : 1;
  u32 DEST_WIDTH     : 1;
  u32 DEST_DREQ      : 1;
  u32 DEST_IGNORE    : 1;
  u32 SRC_INC        : 1;
  u32 SRC_WIDTH      : 1;
  u32 SRC_DREQ       : 1;
  u32 SRC_IGNORE     : 1;
  u32 BURST_LENGTH   : 4;
  u32 PERMAP         : 5;
  u32 WAITS          : 5;
  u32 NO_WIDE_BURSTS : 1;
  u32 _reserved2     : 5;
} dma_transfer_information_t;

typedef struct
{
  u32 INTEN        : 1;
  u32 _reserved    : 2;
  u32 WAIT_RESP    : 1;
  u32 DEST_INC     : 1;
  u32 DEST_WIDTH   : 1;
  u32 DEST_DREQ    : 1;
  u32 DEST_IGNORE  : 1;
  u32 SRC_INC      : 1;
  u32 SRC_WIDTH    : 1;
  u32 SRC_DREQ     : 1;
  u32 SRC_IGNORE   : 1;
  u32 BURST_LENGTH : 4;
  u32 PERMAP       : 5;
  u32 WAITS        : 5;
  u32 _reserved2   : 6;
} dma_lite_transfer_information_t;

typedef struct
{
  u32 XLENGTH   : 16;
  u32 YLENGTH   : 14;
  u32 _reserved : 2;
} dma_transfer_length_t;

typedef struct
{
  u32 XLENGTH   : 16;
  u32 _reserved : 16;
} dma_lite_transfer_length_t;

typedef struct
{
  u32 S_STRIDE : 16;
  u32 D_STRIDE : 16;
} dma_stride_t;

typedef struct
{
  u32 READ_LAST_NOT_SET_ERROR : 1;
  u32 FIFO_ERROR              : 1;
  u32 READ_ERROR              : 1;
  u32 _reserved               : 1;
  u32 OUTSTANDING_WRITES      : 4;
  u32 DMA_ID                  : 8;
  u32 DMA_STATE               : 8;
  u32 VERSION                 : 3;
  u32 LITE                    : 1;
  u32 _reserved2              : 3;
} dma_debug_t;

typedef struct
{
  u32 INT0      : 1;
  u32 INT1      : 1;
  u32 INT2      : 1;
  u32 INT3      : 1;
  u32 INT4      : 1;
  u32 INT5      : 1;
  u32 INT6      : 1;
  u32 INT7      : 1;
  u32 INT8      : 1;
  u32 INT9      : 1;
  u32 INT10     : 1;
  u32 INT11     : 1;
  u32 INT12     : 1;
  u32 INT13     : 1;
  u32 INT14     : 1;
  u32 INT15     : 1;
  u32 _reserved : 16;
} dma_interrupt_status_t;

typedef struct
{
  u32 EN0       : 1;
  u32 EN1       : 1;
  u32 EN2       : 1;
  u32 EN3       : 1;
  u32 EN4       : 1;
  u32 EN5       : 1;
  u32 EN6       : 1;
  u32 EN7       : 1;
  u32 EN8       : 1;
  u32 EN9       : 1;
  u32 EN10      : 1;
  u32 EN11      : 1;
  u32 EN12      : 1;
  u32 EN13      : 1;
  u32 EN14      : 1;
  u32 EN15      : 1;
  u32 _reserved : 16;
} dma_enable_t;

typedef enum
{
  DMA_DREQ_ALWAYS_ON = 0,
  DMA_DREQ_DSI = 1,
  DMA_DREQ_PCM_TX = 2,
  DMA_DREQ_PCM_RX = 3,
  DMA_DREQ_SMI = 4,
  DMA_DREQ_PWM = 5,
  DMA_DREQ_SPI_TX = 6,
  DMA_DREQ_SPI_RX = 7,
  DMA_DREQ_BSC_SLAVE_TX = 8,
  DMA_DREQ_BSC_SLAVE_RX = 9,
  DMA_DREQ_EMMC = 11,
  DMA_DREQ_UART_TX = 12,
  DMA_DREQ_SD_HOST = 13,
  DMA_DREQ_UART_RX = 14,
  // DMA_DREQ_DSI_         = 15, // Duplicate?
  DMA_DREQ_SLIMBUX_MCTX = 16,
  DMA_DREQ_HDMI = 17,
  DMA_DREQ_SLIMBUS_MCRX = 18,
  DMA_DREQ_SLIMBUS_DC0 = 19,
  DMA_DREQ_SLIMBUS_DC1 = 20,
  DMA_DREQ_SLIMBUS_DC2 = 21,
  DMA_DREQ_SLIMBUS_DC3 = 22,
  DMA_DREQ_SLIMBUS_DC4 = 23,
  DMA_DREQ_SCALER_FIFO_0_SMI = 24,
  DMA_DREQ_SCALER_FIFO_1_SMI = 25,
  DMA_DREQ_SCALER_FIFO_2_SMI = 26,
  DMA_DREQ_SLIMBUS_DC5 = 27,
  DMA_DREQ_SLIMBUS_DC6 = 28,
  DMA_DREQ_SLIMBUS_DC7 = 29,
  DMA_DREQ_SLIMBUS_DC8 = 30,
  DMA_DREQ_SLIMBUS_DC9 = 31,
} DMA_DREQ_SIGNAL;

typedef struct dma_control_block_t dma_control_block_t;
struct dma_control_block_t
{
  dma_transfer_information_t transfer_information; // TI
  dma_addr_t source_address;                         // SOURCE_AD
  dma_addr_t destination_address;                    // DEST_AD
  dma_transfer_length_t transfer_length;           // TXFR_LEN
  dma_stride_t stride;                             // STRIDE
  dma_addr_t next_control_block;                     // NEXTCONBK
  u32 _reserved[2];
};

typedef struct
{
  __iomem dma_control_status_t CS;
  __iomem u32 CONBLK_AD;
  __iomem dma_transfer_information_t TI;
  __iomem u32 SOURCE_AD;
  __iomem u32 DEST_AD;
  __iomem dma_transfer_length_t TXFR_LEN;
  __iomem dma_stride_t STRIDE;
  __iomem u32 NEXTCONBK;
  __iomem dma_debug_t DEBUG;
} bcm283x_dma_channel_t;

/**
  @brief  External structures, types and interfaces.
*/
typedef enum dma_channel_t
{
  dma_channel_0,
  dma_channel_1,
  dma_channel_2,
  dma_channel_3,
  dma_channel_4,
  dma_channel_5,
  dma_channel_6,
  dma_channel_7,
  dma_channel_8,
  dma_channel_9,
  dma_channel_10,
  dma_channel_11,
  dma_channel_12,
  dma_channel_13,
  dma_channel_14,
  // Sorry channel 15, you're weird
  dma_channel_max,
} dma_channel_t;

void bcm283x_dma_init(void __iomem *base);
void bcm283x_dma_reset(dma_channel_t channel);
void bcm283x_dma_set_control_block(dma_channel_t channel, dma_addr_t control_block_bus_address);
dma_addr_t bcm283x_dma_get_control_block(dma_channel_t channel);
void bcm283x_dma_enable(dma_channel_t channel, bool enable);
bool bcm283x_dma_active(dma_channel_t channel);

#endif // __BCM283X_DMA_KERNEL__