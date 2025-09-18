#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x2c784b09, "rpi_firmware_get" },
	{ 0x50c2ae54, "rpi_firmware_property" },
	{ 0x63e9296, "rpi_firmware_put" },
	{ 0x122c3a7e, "_printk" },
	{ 0x7b69a1bb, "of_find_node_opts_by_path" },
	{ 0x78580170, "of_get_property" },
	{ 0xed26f890, "of_node_put" },
	{ 0x39ff040a, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "5FC90AD930436F730A5C36C");
