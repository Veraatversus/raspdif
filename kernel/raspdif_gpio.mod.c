#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x122c3a7e, "_printk" },
	{ 0x47229b5c, "gpio_request" },
	{ 0xd9ec4b80, "gpio_to_desc" },
	{ 0xf0024008, "gpiod_direction_output_raw" },
	{ 0xea82d349, "hrtimer_init" },
	{ 0xc0b7c197, "hrtimer_start_range_ns" },
	{ 0xfe990052, "gpio_free" },
	{ 0x178f2652, "gpiod_set_raw_value" },
	{ 0x135bb7ec, "hrtimer_forward" },
	{ 0x102fe6de, "hrtimer_cancel" },
	{ 0xcb7131a2, "param_ops_uint" },
	{ 0xdc43cf22, "param_ops_int" },
	{ 0x39ff040a, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "19AC1DED6DB509F2F399CA0");
