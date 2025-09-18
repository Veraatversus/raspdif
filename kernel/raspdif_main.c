#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <sound/soc.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <linux/io.h>
#include <linux/err.h>
#include <linux/dma-mapping.h> // For dma_alloc_coherent
#include <linux/slab.h> // For kmalloc
#include <linux/delay.h> // For udelay
#include <linux/math64.h> // For div_s64
#include <linux/string.h> // For memset
#include <linux/stddef.h> // For offsetof

#include "rpi_info_mod.h"
#include "bcm283x.h"
#include "bcm283x_clock.h"
#include "bcm283x_dma.h"
#include "bcm283x_gpio.h"
#include "bcm283x_pcm.h"
#include "raspdif_kernel.h" // For raspdif_control_t, etc.
#include "spdif.h" // For spdif_block_t, etc.

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Google");
MODULE_DESCRIPTION("Raspberry Pi S/PDIF main driver module");

// Global pointer to the BCM283x base address
void __iomem *bcm283x_base_addr = NULL;

// Private data for the PCM device
struct raspdif_pcm_data {
    raspdif_control_t *control_virt;
    dma_addr_t control_phys;
    dma_channel_t dma_channel;
};

static int pcm_open(struct snd_pcm_substream *substream)
{
    struct raspdif_pcm_data *data = kzalloc(sizeof(*data), GFP_KERNEL);
    if (!data)
        return -ENOMEM;

    substream->runtime->private_data = data;
    return 0;
}

static int pcm_close(struct snd_pcm_substream *substream)
{
    kfree(substream->runtime->private_data);
    substream->runtime->private_data = NULL;
    return 0;
}

static void raspdif_generate_dma_control_blocks(raspdif_control_t* b_control, raspdif_control_t* v_control)
{
  // Construct references to PCM peripheral at its bus addresses
  bcm283x_pcm_t* b_pcm = (bcm283x_pcm_t*)(bcm283x_base_addr + PCM_BASE_OFFSET); // Use the mapped base address

  // Zero-init all control blocks
  memset((void*)v_control->control_blocks, 0, RASPDIF_BUFFER_COUNT * sizeof(dma_control_block_t));

  size_t i; // Changed from u32
  for (i = 0; i < RASPDIF_BUFFER_COUNT; i++)
  {
    // Configure DMA control block for this buffer
    dma_control_block_t* control = &v_control->control_blocks[i];

    control->transfer_information.NO_WIDE_BURSTS = 1;
    control->transfer_information.PERMAP = DMA_DREQ_PCM_TX;
    control->transfer_information.DEST_DREQ = 1;
    control->transfer_information.WAIT_RESP = 1;
    control->transfer_information.SRC_INC = 1;

    control->source_address = (u32)(b_control->buffers[i].sample); // Changed from PTR32_CAST(&b_control->buffers[i]);
    control->destination_address = (u32)(&b_pcm->FIFO_A); // Changed from PTR32_CAST(&b_pcm->FIFO_A);
    control->transfer_length.XLENGTH = sizeof(raspdif_buffer_t);

    // Point to next block, or first if at end
    control->next_control_block = (u32)(&b_control->control_blocks[(i + 1) % RASPDIF_BUFFER_COUNT]); // Changed from PTR32_CAST
  }

  // Check that blocks loop
  // assert(v_control->control_blocks[RASPDIF_BUFFER_COUNT - 1].next_control_block == (u32)(&b_control->control_blocks[0])); // Removed assert
}

static int pcm_hw_params(struct snd_pcm_substream *substream,
                         struct snd_pcm_hw_params *hw_params)
{
    struct raspdif_pcm_data *data = substream->runtime->private_data;
    int ret;
    unsigned int rate = params_rate(hw_params);
    snd_pcm_format_t format = params_format(hw_params);

    pr_info("raspdif_mod: hw_params: rate=%u, format=%d\n", rate, format);

    // Set buffer size and period size
    ret = snd_pcm_lib_malloc_pages(substream, params_buffer_bytes(hw_params));
    if (ret < 0)
        return ret;

    // Porting raspdif_init logic here
    // Initialize BCM peripheral drivers (already done in probe)

    // Save DMA channel
    // Use a non-LITE DMA channel for better performance.
    // Channel 4 is a safe choice as it is not reserved by the firmware.
    data->dma_channel = is_pi4() ? dma_channel_5 : dma_channel_4;
    pr_info("raspdif_mod: Initializing with DMA channel %d.\n", data->dma_channel);

    // Allocate buffers and control blocks in physical memory
                                                                                                                                                                                            data->control_virt = dma_alloc_coherent(substream->runtime->dma_device, sizeof(raspdif_control_t),
                                            &data->control_phys, GFP_KERNEL);
    if (!data->control_virt) {
        pr_err("raspdif_mod: Failed to allocate coherent DMA memory.\n");
        return -ENOMEM;
    }

    // Control blocks reference PCM and each other via bus addresses
    // Application accesses blocks via virtual addresses.
    // Shortcuts to control structures in both domains
    raspdif_control_t* b_control = (raspdif_control_t*)(data->control_phys);
    raspdif_control_t* v_control = data->control_virt;

    // Generate DMA control blocks for each SPDIF buffer
    raspdif_generate_dma_control_blocks(b_control, v_control);

    // Configure DMA channel to load PCM from the buffers
    bcm283x_dma_reset(data->dma_channel);
    bcm283x_dma_set_control_block(data->dma_channel, data->control_phys + offsetof(raspdif_control_t, control_blocks));

    // Calculate required PCM clock rate for sample rate
    double spdif_clock = (double)rate * 64.0 * 2.0;
    pr_info("raspdif_mod: Calculated SPDIF clock of %g Hz for sample rate of %u Hz.\n", spdif_clock, rate);

    double pll_freq_hz = is_pi4() ? 750e6 : 500e6;
    double divisor = (pll_freq_hz / spdif_clock);

    u16 divi = (u16)divisor;
    u16 divf = (u16)((divisor - divi) * 4096);
    pr_info("raspdif_mod: Calculated DIVI: %d, DIVF: %d.\n", divi, divf);

    clock_configuration_t clock_config;
    clock_config.source = clock_source_plld;       // 500 MHz, or 750 MHz on Pi 4
    clock_config.mash = clock_mash_filter_3_stage; // MASH filters required for non-integer division
    clock_config.invert = false;
    clock_config.divi = divi;
    clock_config.divf = divf;

    bcm283x_clock_configure(clock_peripheral_pcm, &clock_config);
    bcm283x_clock_enable(clock_peripheral_pcm, true);

    // Reset PCM peripheral
    bcm283x_pcm_reset();

    // Configure PCM frame, clock and sync modes
    pcm_configuration_t pcm_config;
    memset(&pcm_config, 0, sizeof(pcm_configuration_t));

    pcm_config.frame_sync.length = 1; // FS is unused in SPDIF but useful for debugging
    pcm_config.frame_sync.invert = false;
    pcm_config.frame_sync.mode = pcm_frame_sync_master;

    pcm_config.clock.invert = false;
    pcm_config.clock.mode = pcm_clock_master;

    pcm_config.frame.tx_mode = pcm_frame_unpacked;
    pcm_config.frame.rx_mode = pcm_frame_unpacked;

    pcm_config.frame.length = 32; // PCM peripheral will transmit 32 bit chunks
    bcm283x_pcm_configure(&pcm_config);

    // Enable PCM DMA request and FIFO thresholds
    pcm_dma_config_t dma_config;
    memset(&dma_config, 0, sizeof(pcm_dma_config_t));

    dma_config.tx_threshold = 32;
    dma_config.tx_panic = 16;
    bcm283x_pcm_configure_dma(true, &dma_config);

    // Configure the transmit channel 1 for 32 bits
    pcm_channel_config_t tx_config;
    tx_config.width = 32;
    tx_config.position = 0;
    bcm283x_pcm_configure_transmit_channels(&tx_config, NULL);

    // Clear FIFOs just in case
    bcm283x_pcm_clear_fifos();

    // Configure GPIO 21 as PCM DOUT via AF0
    gpio_configuration_t gpio_config;
    gpio_config.event_detect = gpio_event_detect_none;
    gpio_config.function = gpio_function_af0;
    gpio_config.pull = gpio_pull_no_change;
    bcm283x_gpio_configure_mask(1 << 21, &gpio_config);

    return 0;
}

static int pcm_prepare(struct snd_pcm_substream *substream)
{
    return 0;
}

static int pcm_trigger(struct snd_pcm_substream *substream, int cmd)
{
    return 0;
}

static snd_pcm_uframes_t pcm_pointer(struct snd_pcm_substream *substream)
{
    return 0;
}

static struct snd_pcm_ops pcm_ops = {
    .open = pcm_open,
    .close = pcm_close,
    .ioctl = snd_pcm_lib_ioctl,
    .hw_params = pcm_hw_params,
    .prepare = pcm_prepare,
    .trigger = pcm_trigger,
    .pointer = pcm_pointer,
};

static const struct snd_pcm_hardware raspdif_pcm_hardware = {
    .info = SNDRV_PCM_INFO_MMAP |
            SNDRV_PCM_INFO_INTERLEAVED |
            SNDRV_PCM_INFO_RESUME |
            SNDRV_PCM_INFO_MMAP_VALID,
    .formats = SNDRV_PCM_FMTBIT_S16_LE |
               SNDRV_PCM_FMTBIT_S24_LE,
    .rates = SNDRV_PCM_RATE_44100 |
             SNDRV_PCM_RATE_48000 |
             SNDRV_PCM_RATE_88200 |
             SNDRV_PCM_RATE_96000 |
             SNDRV_PCM_RATE_176400 |
             SNDRV_PCM_RATE_192000,
    .rate_min = 44100,
    .rate_max = 192000,
    .channels_min = 2,
    .channels_max = 2,
    .buffer_bytes_max = 64 * 1024, // Example: 64KB
    .period_bytes_min = 1024,      // Example: 1KB
    .period_bytes_max = 16 * 1024, // Example: 16KB
};

static int raspdif_probe(struct platform_device *pdev)
{
    struct snd_card *card;
    struct snd_pcm *pcm;
    int err;

    // Get the physical base address of the BCM283x peripherals
    u32 physical_base = get_peripheral_base();
    u32 length = get_peripheral_size();

    // Map the physical memory to virtual memory
    bcm283x_base_addr = ioremap(physical_base, length);
    if (IS_ERR(bcm283x_base_addr)) {
        pr_err("raspdif_mod: Failed to ioremap BCM283x peripherals\n");
        return PTR_ERR(bcm283x_base_addr);
    }

    // Initialize BCM283x peripherals
    bcm283x_init(bcm283x_base_addr);

    err = snd_card_new(&pdev->dev, -1, "raspdif", THIS_MODULE, 0, &card);
    if (err < 0) {
        return err;
    }

    strcpy(card->driver, "raspdif");
    strcpy(card->shortname, "raspdif");
    sprintf(card->longname, "raspdif");

    err = snd_pcm_new(card, "raspdif pcm", 0, 1, 0, &pcm);
    if (err < 0) {
        snd_card_free(card);
        return err;
    }

    snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_PLAYBACK, &pcm_ops);

    pcm->private_data = card;
    strcpy(pcm->name, "raspdif pcm");

    err = snd_card_register(card);
    if (err < 0) {
        snd_card_free(card);
        return err;
    }

    platform_set_drvdata(pdev, card);

    printk(KERN_INFO "raspdif_mod: probing successful.\n");
    return 0;
}

static void raspdif_remove(struct platform_device *pdev)
{
    struct snd_card *card = platform_get_drvdata(pdev);
    snd_card_free(card);

    // Unmap the physical memory
    if (bcm283x_base_addr) {
        iounmap(bcm283x_base_addr);
        bcm283x_base_addr = NULL;
    }

    printk(KERN_INFO "raspdif_mod: removing...\n");
}

static struct platform_driver raspdif_driver = {
    .driver = {
        .name = "raspdif",
        .owner = THIS_MODULE,
    },
    .probe = raspdif_probe,
    .remove = raspdif_remove,
};

static struct platform_device *raspdif_device;

static int __init raspdif_mod_init(void)
{
    int err;

    raspdif_device = platform_device_alloc("raspdif", -1);
    if (!raspdif_device) {
        return -ENOMEM;
    }

    err = platform_device_add(raspdif_device);
    if (err) {
        platform_device_put(raspdif_device);
        return err;
    }

    return platform_driver_register(&raspdif_driver);
}

static void __exit raspdif_mod_exit(void)
{
    platform_driver_unregister(&raspdif_driver);
    platform_device_unregister(raspdif_device);
}

module_init(raspdif_mod_init);
module_exit(raspdif_mod_exit);