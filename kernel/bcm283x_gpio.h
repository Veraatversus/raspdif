#ifndef __BCM283X_GPIO_KERNEL__
#define __BCM283X_GPIO_KERNEL__

#include <linux/types.h>
#include <linux/io.h> // For __iomem

/**
  @brief  Internal structures, types and constants
*/

#define GPIO_PIN_COUNT (32) // Only 32 pins are used in the current code
#define GPIO_BASE_OFFSET (0x00200000)

typedef enum
{
  GPIO_FUNCTION_INPUT = 0,
  GPIO_FUNCTION_OUTPUT = 1,
  GPIO_FUNCTION_AF0 = 4,
  GPIO_FUNCTION_AF1 = 5,
  GPIO_FUNCTION_AF2 = 6,
  GPIO_FUNCTION_AF3 = 7,
  GPIO_FUNCTION_AF4 = 3,
  GPIO_FUNCTION_AF5 = 2,
} GPIO_FUNCTION;

typedef enum
{
  GPIO_PULL_OFF = 0,
  GPIO_PULL_DOWN = 1,
  GPIO_PULL_UP = 2,
  // 3 - RESERVED
} GPIO_PULL;

typedef struct
{
  u32 FSELx0    : 3;
  u32 FSELx1    : 3;
  u32 FSELx2    : 3;
  u32 FSELx3    : 3;
  u32 FSELx4    : 3;
  u32 FSELx5    : 3;
  u32 FSELx6    : 3;
  u32 FSELx7    : 3;
  u32 FSELx8    : 3;
  u32 FSELx9    : 3;
  u32 _reserved : 2;
} gpio_function_select_x_t;

typedef struct
{
  u32 SET;
} gpio_output_set_x_t;

typedef struct
{
  u32 CLR;
} gpio_output_clear_x_t;

typedef struct
{
  u32 LEV;
} gpio_level_x_t;

typedef struct
{
  u32 EDS;
} gpio_event_status_x_t;

typedef struct
{
  u32 REN;
} gpio_rising_edge_enable_x_t;

typedef struct
{
  u32 FEN;
} gpio_falling_edge_enable_x_t;

typedef struct
{
  u32 HEN;
} gpio_high_detect_enable_x_t;

typedef struct
{
  u32 LEN;
} gpio_low_detect_enable_x_t;

typedef struct
{
  u32 AREN;
} gpio_async_rising_edge_enable_x_t;

typedef struct
{
  u32 AFEN;
} gpio_async_falling_edge_enable_x_t;

typedef struct
{
  u32 PUD       : 2;
  u32 _reserved : 30;
} gpio_pull_up_down_t;

typedef struct
{
  u32 PUDCLK;
} gpio_pull_up_down_clock_x_t;

typedef struct
{
  __iomem gpio_function_select_x_t GPFSELx[6];
  __iomem u32 _reserved;
  __iomem gpio_output_set_x_t GPSETx[2];
  __iomem u32 _reserved2;
  __iomem gpio_output_clear_x_t GPCLRx[2];
  __iomem u32 _reserved3;
  __iomem gpio_level_x_t GPLEVx[2];
  __iomem u32 _reserved4;
  __iomem gpio_event_status_x_t GPEDSx[2];
  __iomem u32 _reserved5;
  __iomem gpio_rising_edge_enable_x_t GPRENx[2];
  __iomem u32 _reserved6;
  __iomem gpio_falling_edge_enable_x_t GPFENx[2];
  __iomem u32 _reserved7;
  __iomem gpio_high_detect_enable_x_t GPHENx[2];
  __iomem u32 _reserved8;
  __iomem gpio_low_detect_enable_x_t GPLENx[2];
  __iomem u32 _reserved9;
  __iomem gpio_async_rising_edge_enable_x_t GPARENx[2];
  __iomem u32 _reserved10;
  __iomem gpio_async_falling_edge_enable_x_t GPAFENx[2];
  __iomem u32 _reserved11;
  __iomem gpio_pull_up_down_t GPPUD;
  __iomem gpio_pull_up_down_clock_x_t GPPUDCLKx[2];
  __iomem u32 _reserved12[4];
  __iomem u32 _test;
} bcm283x_gpio_t;

/**
  @brief  External structures, types and interfaces.
*/
typedef u32 gpio_pin_t;
typedef u32 gpio_pin_mask_t; // Only 32 pins are used in the current code

typedef enum gpio_pull_t
{
  gpio_pull_none = GPIO_PULL_OFF,
  gpio_pull_down = GPIO_PULL_DOWN,
  gpio_pull_up = GPIO_PULL_UP,
  gpio_pull_no_change,
} gpio_pull_t;

typedef enum gpio_function_t
{
  gpio_function_input = GPIO_FUNCTION_INPUT,
  gpio_function_output = GPIO_FUNCTION_OUTPUT,
  gpio_function_af0 = GPIO_FUNCTION_AF0,
  gpio_function_af1 = GPIO_FUNCTION_AF1,
  gpio_function_af2 = GPIO_FUNCTION_AF2,
  gpio_function_af3 = GPIO_FUNCTION_AF3,
  gpio_function_af4 = GPIO_FUNCTION_AF4,
  gpio_function_af5 = GPIO_FUNCTION_AF5,
} gpio_function_t;

typedef enum gpio_event_detect_t
{
  gpio_event_detect_none,
  gpio_event_detect_rising_edge,
  gpio_event_detect_falling_edge,
  gpio_event_detect_any_edge,
  gpio_event_detect_high_level,
  gpio_event_detect_low_level,
  gpio_event_detect_rising_edge_async,
  gpio_event_detect_falling_edge_async,
  // gpio_event_detect_any_edge_async, // TODO Unknown if async edges can be combined.
} gpio_event_detect_t;

typedef struct gpio_configuration_t
{
  gpio_function_t function;
  gpio_pull_t pull;
  gpio_event_detect_t event_detect;
} gpio_configuration_t;

void bcm283x_gpio_init(void __iomem *base);
void bcm283x_gpio_configure(gpio_pin_t pin, const gpio_configuration_t* config);
void bcm283x_gpio_configure_mask(gpio_pin_mask_t mask, const gpio_configuration_t* config);
void bcm283x_gpio_set(gpio_pin_t pin);
void bcm283x_gpio_set_mask(gpio_pin_mask_t mask);
void bcm283x_gpio_clear(gpio_pin_t pin);
void bcm283x_gpio_clear_mask(gpio_pin_mask_t mask);

#endif // __BCM283X_GPIO_KERNEL__
