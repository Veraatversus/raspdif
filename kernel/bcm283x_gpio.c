#include <linux/kernel.h>
#include <linux/io.h> // For readl, writel
#include <linux/delay.h> // For udelay

#include "bcm283x.h"
#include "bcm283x_gpio.h"

static void __iomem *gpio_base = NULL;

/**
  @brief  Initialize the GPIO object at the given base address

  @param  base Base address of GPIO peripheral
  @retval none
*/
void bcm283x_gpio_init(void __iomem *base)
{
  gpio_base = base;
}

/**
  @brief  Set the GPIO pin function

  @param  pin GPIO pin to set
  @param  function GPIO function to set
  @retval none
*/
static void bcm283x_gpio_set_function(gpio_pin_t pin, gpio_function_t function)
{
  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;
  u32 fsel_reg_idx = pin / 10;
  u32 fsel_bit_pos = (pin % 10) * 3; // 3 bits per FSEL

  u32 reg_val = readl(&gpio_reg->GPFSELx[fsel_reg_idx]);
  reg_val &= ~(0x7 << fsel_bit_pos); // Clear current function
  reg_val |= (function << fsel_bit_pos); // Set new function
  writel(reg_val, &gpio_reg->GPFSELx[fsel_reg_idx]);
}

/**
  @brief  Configure the target GPIO pin

  @param  pin GPIO pin to configure
  @param  config GPIO configuration to set
  @retval void
*/
void bcm283x_gpio_configure(gpio_pin_t pin, const gpio_configuration_t* config)
{
  // assert(gpio_base != NULL);
  // assert(config != NULL);
  // assert(pin < GPIO_PIN_COUNT);

  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;

  bcm283x_gpio_set_function(pin, config->function);

  // Determine which 32-bit "bank" the pin is in
  u32 bank = pin / 32;

  // Construct a mask for the pin number in it's bank
  u32 mask = 1 << (pin % 32);

  // Clear all event registers
  writel(readl(&gpio_reg->GPRENx[bank]) & ~mask, &gpio_reg->GPRENx[bank]);
  writel(readl(&gpio_reg->GPFENx[bank]) & ~mask, &gpio_reg->GPFENx[bank]);
  writel(readl(&gpio_reg->GPHENx[bank]) & ~mask, &gpio_reg->GPHENx[bank]);
  writel(readl(&gpio_reg->GPLENx[bank]) & ~mask, &gpio_reg->GPLENx[bank]);
  writel(readl(&gpio_reg->GPARENx[bank]) & ~mask, &gpio_reg->GPARENx[bank]);
  writel(readl(&gpio_reg->GPAFENx[bank]) & ~mask, &gpio_reg->GPAFENx[bank]);

  switch (config->event_detect)
  {
    case gpio_event_detect_none:
      // Do nothing
      break;

    case gpio_event_detect_rising_edge:
      writel(readl(&gpio_reg->GPRENx[bank]) | mask, &gpio_reg->GPRENx[bank]);
      break;

    case gpio_event_detect_falling_edge:
      writel(readl(&gpio_reg->GPFENx[bank]) | mask, &gpio_reg->GPFENx[bank]);
      break;

    case gpio_event_detect_any_edge:
      writel(readl(&gpio_reg->GPRENx[bank]) | mask, &gpio_reg->GPRENx[bank]);
      writel(readl(&gpio_reg->GPFENx[bank]) | mask, &gpio_reg->GPFENx[bank]);
      break;

    case gpio_event_detect_high_level:
      writel(readl(&gpio_reg->GPHENx[bank]) | mask, &gpio_reg->GPHENx[bank]);
      break;

    case gpio_event_detect_low_level:
      writel(readl(&gpio_reg->GPLENx[bank]) | mask, &gpio_reg->GPLENx[bank]);
      break;

    case gpio_event_detect_rising_edge_async:
      writel(readl(&gpio_reg->GPARENx[bank]) | mask, &gpio_reg->GPARENx[bank]);
      break;

    case gpio_event_detect_falling_edge_async:
      writel(readl(&gpio_reg->GPAFENx[bank]) | mask, &gpio_reg->GPAFENx[bank]);
      break;

    default:
      break;
  }

  if (config->pull != gpio_pull_no_change)
  {
    // Set the mode bits
    writel(config->pull, &gpio_reg->GPPUD);

    // Wait at least 150 cycles. Total guess.
    udelay(10);

    // Set the clock bit for target pin
    writel(readl(&gpio_reg->GPPUDCLKx[bank]) | mask, &gpio_reg->GPPUDCLKx[bank]);

    // Wait 150 more cycles
    udelay(10);

    // Clear clock
    writel(readl(&gpio_reg->GPPUDCLKx[bank]) & ~mask, &gpio_reg->GPPUDCLKx[bank]);
  }
}

/**
  @brief  Configure a group of pins indicated by the provided mask

  @param  mask GPIO pin mask to configure
  @param  config GPIO configuration to set
  @retval void
*/
void bcm283x_gpio_configure_mask(gpio_pin_mask_t mask, const gpio_configuration_t* config)
{
  gpio_pin_t pin = 0;
  while (mask)
  {
    if (mask & 0x01)
      bcm283x_gpio_configure(pin, config);

    mask >>= 1;
    pin++;
  }
}

/**
  @brief  Set the target GPIO pin

  @param  pin GPIO pin to set
  @retval void
*/
void bcm283x_gpio_set(gpio_pin_t pin)
{
  // assert(gpio_base != NULL);
  // assert(pin < GPIO_PIN_COUNT);

  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;

  // Determine which 32-bit "bank" the pin is in
  u32 bank = pin / 32;

  // Construct a mask for the pin number in it's bank
  u32 mask = 1 << (pin % 32);

  writel(mask, &gpio_reg->GPSETx[bank]);
}

/**
  @brief  Set all GPIO pins in the input mask

  @param  mask GPIO pin mask to set
  @retval void
*/
void bcm283x_gpio_set_mask(gpio_pin_mask_t mask)
{
  // assert(gpio_base != NULL);

  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;

  writel(mask, &gpio_reg->GPSETx[0]);
}

/**
  @brief  Clear the target GPIO pin

  @param  pin GPIO pin to set
  @retval void
*/
void bcm283x_gpio_clear(gpio_pin_t pin)
{
  // assert(gpio_base != NULL);
  // assert(pin < GPIO_PIN_COUNT);

  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;

  // Determine which 32-bit "bank" the pin is in
  u32 bank = pin / 32;

  // Construct a mask for the pin number in it's bank
  u32 mask = 1 << (pin % 32);

  writel(mask, &gpio_reg->GPCLRx[bank]);
}

/**
  @brief  Clear all GPIO pins in the input mask

  @param  mask GPIO pin mask to clear
  @retval void
*/
void bcm283x_gpio_clear_mask(gpio_pin_mask_t mask)
{
  // assert(gpio_base != NULL);

  bcm283x_gpio_t* gpio_reg = (bcm283x_gpio_t*)gpio_base;

  writel(mask, &gpio_reg->GPCLRx[0]);
}