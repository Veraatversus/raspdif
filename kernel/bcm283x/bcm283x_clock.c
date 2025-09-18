#include <linux/kernel.h>
#include <linux/io.h> // For readl, writel

#include "bcm283x.h"
#include "bcm283x_clock.h"

static void __iomem *clock_base = NULL;

/**
  @brief  Initialize the Clock object at the given base address

  @param  base Base address of Clock peripheral
  @retval none
*/
void bcm283x_clock_init(void __iomem *base)
{
  // assert(base != NULL); // Kernel functions don't use assert
  // assert(clock == NULL);

  clock_base = base;
}

/**
  @brief  Fetch the clock configuration structure for the given peripheral

  @param  peripheral Target peripheral to fetch clock config for
  @retval bcm283x_clock_t*
*/
static bcm283x_clock_t* bcm283x_clock_get_peripheral_clock(clock_peripheral_t peripheral)
{
  // assert(clock_base != NULL);
  // assert(peripheral < clock_peripheral_max);

  u32 offset = 0;
  switch (peripheral)
  {
    case clock_peripheral_gp0:
      offset = CLOCK_GP0_OFFSET;
      break;

    case clock_peripheral_gp1:
      offset = CLOCK_GP1_OFFSET;
      break;

    case clock_peripheral_gp2:
      offset = CLOCK_GP2_OFFSET;
      break;

    case clock_peripheral_pcm:
      offset = CLOCK_PCM_OFFSET;
      break;

    case clock_peripheral_pwm:
      offset = CLOCK_PWM_OFFSET;
      break;

    default:
      return NULL;
  }

  return (bcm283x_clock_t*)(clock_base + offset);
}

/**
  @brief  Enable or disable the target peripheral's clock

  @param  peripheral Target peripheral clock to enable
  @param  enable Enable the peripheral clock
  @retval void
*/
void bcm283x_clock_enable(clock_peripheral_t peripheral, bool enable)
{
  bcm283x_clock_t* clock_reg = bcm283x_clock_get_peripheral_clock(peripheral);

  // assert(clock_reg != NULL);

  // Read existing control register
  u32 control_val = readl(&clock_reg->CTL);
  clock_control_t control = *(clock_control_t*)&control_val;

  // Set password and enable bits
  control.PASSWD = CLOCK_MANAGER_PASSWORD;
  control.ENAB = enable;

  // Write updated register to device
  writel(*(u32*)&control, &clock_reg->CTL);
}

/**
  @brief  Wait for the peripheral clock to be idle

  @param  peripheral Target peripheral clock wait on
  @retval void
*/
void bcm283x_clock_wait_busy(clock_peripheral_t peripheral)
{
  bcm283x_clock_t* clock_reg = bcm283x_clock_get_peripheral_clock(peripheral);

  // assert(clock_reg != NULL);

  while (readl(&clock_reg->CTL) & (1 << 7)) // Check BUSY bit
  {
  }
}

/**
  @brief  Configure the target peripheral clock source and divisor

  @param  peripheral Target peripheral clock to configure
  @param  config Clock configuration to load
  @retval void
*/
void bcm283x_clock_configure(clock_peripheral_t peripheral, const clock_configuration_t* config)
{
  // assert(config != NULL);

  // assert(config->divi > 0 && config->divi < 4096);
  // assert(config->divf >= 0 && config->divf < 4096);

  bcm283x_clock_t* clock_reg = bcm283x_clock_get_peripheral_clock(peripheral);

  // assert(clock_reg != NULL);

  // Read existing control register to prevent changing other bits when disabling
  u32 control_val = readl(&clock_reg->CTL);
  clock_control_t control = *(clock_control_t*)&control_val;
  control.PASSWD = CLOCK_MANAGER_PASSWORD;
  control.ENAB = 0; // Disable clock generator

  writel(*(u32*)&control, &clock_reg->CTL);

  // Wait for idle
  while (readl(&clock_reg->CTL) & (1 << 7)) // Check BUSY bit
  {
  }

  // Re configure source, mash and flip bits
  control_val = 0;
  control = *(clock_control_t*)&control_val;
  control.PASSWD = CLOCK_MANAGER_PASSWORD;
  control.SRC = config->source;
  control.MASH = config->mash;
  control.FLIP = config->invert;

  // Configure divisor
  u32 divisor_val = 0;
  clock_divisor_t divisor = *(clock_divisor_t*)&divisor_val;
  divisor.PASSWD = CLOCK_MANAGER_PASSWORD;
  divisor.DIVI = config->divi;
  divisor.DIVF = config->divf;

  // Write to device
  writel(*(u32*)&control, &clock_reg->CTL);
  writel(*(u32*)&divisor, &clock_reg->DIV);
}
