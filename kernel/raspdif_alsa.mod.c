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
	{ 0x37a0cba, "kfree" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0xf9a482f9, "msleep" },
	{ 0x1000e51, "schedule" },
	{ 0x7de1fda7, "wake_up_process" },
	{ 0x7135ea23, "kthread_stop" },
	{ 0xc8875c6, "snd_card_free" },
	{ 0xc9f460d6, "platform_device_unregister" },
	{ 0x52c5c991, "__kmalloc_noprof" },
	{ 0x92fc2eae, "kmalloc_caches" },
	{ 0xf7a7b9dd, "__kmalloc_cache_noprof" },
	{ 0xdcb764ad, "memset" },
	{ 0x108d87cb, "platform_device_register_full" },
	{ 0xdd3589aa, "snd_card_new" },
	{ 0xf062c5c4, "snd_pcm_new" },
	{ 0x700db2c3, "snd_pcm_set_ops" },
	{ 0xe54541ab, "snd_pcm_lib_preallocate_pages_for_all" },
	{ 0x91cbd6c8, "snd_card_register" },
	{ 0x678b0c30, "kthread_create_on_node" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xacbd1b84, "snd_pcm_lib_ioctl" },
	{ 0x39ff040a, "module_layout" },
};

MODULE_INFO(depends, "snd,snd-pcm");


MODULE_INFO(srcversion, "CB57371E8A409075D932920");
