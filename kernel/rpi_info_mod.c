#include "rpi_info_mod.h"
#include <soc/bcm2835/raspberrypi-firmware.h>
#include <linux/of.h>
#include <linux/io.h>

MODULE_LICENSE("GPL");

static u32 rpi_revision = 0;

static void init_rpi_revision(void)
{
    struct rpi_firmware *fw;
    int ret;

    if (rpi_revision != 0) {
        return;
    }

    fw = rpi_firmware_get(NULL);
    if (!fw) {
        pr_err("raspdif_mod: Failed to get firmware handle\n");
        return;
    }

    ret = rpi_firmware_property(fw, RPI_FIRMWARE_GET_BOARD_REVISION, &rpi_revision, sizeof(rpi_revision));
    if (ret) {
        pr_err("raspdif_mod: Failed to get board revision\n");
    }

    rpi_firmware_put(fw);
}

u32 get_rpi_revision(void)
{
    init_rpi_revision();
    return rpi_revision;
}

int is_pi4(void)
{
    init_rpi_revision();
    // New style revision codes
    if (rpi_revision & (1 << 23)) {
        return ((rpi_revision >> 12) & 0xFF) == 0x11;
    }
    return 0;
}

u32 get_peripheral_base(void)
{
    init_rpi_revision();
    if (is_pi4()) {
        return 0xFE000000;
    }

    // Check for Pi 2/3
    if (rpi_revision & (1 << 23)) {
        int model = (rpi_revision >> 4) & 0xFF;
        if (model >= 0x9 && model <= 0x10) { // Pi2, Pi3, CM3
             return 0x3F000000;
        }
    }
    
    // Pi 1 or Zero
    return 0x20000000;
}

u32 get_peripheral_size(void)
{
    struct device_node *np;
    const __be32 *prop;
    u32 size = 0;

    np = of_find_node_by_path("/soc/ranges");
    if (!np) {
        return 0;
    }

    prop = of_get_property(np, "ranges", NULL);
    if (!prop) {
        of_node_put(np);
        return 0;
    }

#ifdef CONFIG_ARCH_DMA_ADDR_T_64BIT
    size = be32_to_cpu(prop[2]);
#else
    size = be32_to_cpu(prop[1]);
#endif

    of_node_put(np);

    if (size == 0)
        size = is_pi4() ? 0x1000000 : 0x1000000;

    return size;
}

u32 get_sdram_bus_address(void)
{
    init_rpi_revision();
    if (is_pi4()) {
        return 0xC0000000;
    }
    if (rpi_revision & (1 << 23)) {
        return 0xC0000000;
    }
    return 0x40000000;
}
