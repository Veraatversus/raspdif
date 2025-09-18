#ifndef __BCM283X_CLOCK_KERNEL__
#define __BCM283X_CLOCK_KERNEL__

#include <linux/types.h>
#include <linux/io.h> // For __iomem

/**
  @brief  Internal structures, types and constants
*/

#define CLOCK_BASE_OFFSET (0x00101000)
#define CLOCK_GP0_OFFSET  (0x70)
#define CLOCK_GP1_OFFSET  (0x78)
#define CLOCK_GP2_OFFSET  (0x80)
#define CLOCK_PCM_OFFSET  (0x98)
#define CLOCK_PWM_OFFSET  (0xA0)

#define CLOCK_MANAGER_PASSWORD (0x5A)

typedef enum
{
  CLOCK_MASH_NONE = 0,
  CLOCK_MASH_1_STAGE = 1,
  CLOCK_MASH_2_STAGE = 2,
  CLOCK_MASH_3_STAGE = 3,
} CLOCK_MASH;

typedef enum
{
  CLOCK_SOURCE_GND = 0,
  CLOCK_SOURCE_OSCILLATOR = 1,
  CLOCK_SOURCE_TEST_DEBUG0 = 2,
  CLOCK_SOURCE_TEST_DEBUG1 = 3,
  CLOCK_SOURCE_PLLA = 4,
  CLOCK_SOURCE_PLLC = 5,
  CLOCK_SOURCE_PLLD = 6,
  CLOCK_SOURCE_HDMI_AUX = 7,
  // 8 - 15 also GND
} CLOCK_SOURCE;

typedef struct
{
  u32 SRC        : 4;
  u32 ENAB       : 1;
  u32 KILL       : 1;
  u32 _reserved  : 1;
  u32 BUSY       : 1;
  u32 FLIP       : 1;
  u32 MASH       : 2;
  u32 _reserved2 : 13;
  u32 PASSWD     : 8;
} clock_control_t;

typedef struct
{
  u32 DIVF   : 12;
  u32 DIVI   : 12;
  u32 PASSWD : 8;
} clock_divisor_t;

typedef struct
{
  __iomem clock_control_t CTL;
  __iomem clock_divisor_t DIV;
} bcm283x_clock_t;

/**
  @brief  External structures, types and interfaces.
*/

typedef enum clock_peripheral_t
{
  clock_peripheral_gp0,
  clock_peripheral_gp1,
  clock_peripheral_gp2,
  clock_peripheral_pcm,
  clock_peripheral_pwm,
  clock_peripheral_max,
} clock_peripheral_t;

typedef enum clock_source_t
{
  clock_source_ground = CLOCK_SOURCE_GND,
  clock_source_oscillator = CLOCK_SOURCE_OSCILLATOR,
  clock_source_plla = CLOCK_SOURCE_PLLA,
  clock_source_pllc = CLOCK_SOURCE_PLLC,
  clock_source_plld = CLOCK_SOURCE_PLLD,
  clock_source_hdmi_aux = CLOCK_SOURCE_HDMI_AUX,
} clock_source_t;

typedef enum clock_mash_filter_t
{
  clock_mash_filter_none = CLOCK_MASH_NONE,
  clock_mash_filter_1_stage = CLOCK_MASH_1_STAGE,
  clock_mash_filter_2_stage = CLOCK_MASH_2_STAGE,
  clock_mash_filter_3_stage = CLOCK_MASH_3_STAGE,
} clock_mash_filter_t;

typedef struct clock_configuration_t
{
  clock_source_t source;
  clock_mash_filter_t mash;
  bool invert;
  u16 divi;
  u16 divf;
} clock_configuration_t;

void bcm283x_clock_init(void __iomem *base);
void bcm283x_clock_configure(clock_peripheral_t peripheral, const clock_configuration_t* config);
void bcm283x_clock_wait_busy(clock_peripheral_t peripheral);
void bcm283x_clock_enable(clock_peripheral_t peripheral, bool enable);

#endif // __BCM283X_CLOCK_KERNEL__
