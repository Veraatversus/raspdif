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
	{ 0x139d980e, "platform_device_alloc" },
	{ 0x9b25d488, "platform_device_add" },
	{ 0xf970cbeb, "__platform_driver_register" },
	{ 0xdf3d1827, "platform_device_put" },
	{ 0xc8875c6, "snd_card_free" },
	{ 0x122c3a7e, "_printk" },
	{ 0xdd3589aa, "snd_card_new" },
	{ 0xf062c5c4, "snd_pcm_new" },
	{ 0x700db2c3, "snd_pcm_set_ops" },
	{ 0x91cbd6c8, "snd_card_register" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xcca99c87, "snd_pcm_lib_malloc_pages" },
	{ 0x25e47ffd, "platform_driver_unregister" },
	{ 0xc9f460d6, "platform_device_unregister" },
	{ 0xacbd1b84, "snd_pcm_lib_ioctl" },
	{ 0x39ff040a, "module_layout" },
};

MODULE_INFO(depends, "snd,snd-pcm");


MODULE_INFO(srcversion, "BE4241840DD071ACFD63084");
