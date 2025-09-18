#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <sound/soc.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include "rpi_info_mod.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Gemini");
MODULE_DESCRIPTION("Raspberry Pi S/PDIF driver");

static int pcm_open(struct snd_pcm_substream *substream)
{
    return 0;
}

static int pcm_close(struct snd_pcm_substream *substream)
{
    return 0;
}

static int pcm_hw_params(struct snd_pcm_substream *substream,
                         struct snd_pcm_hw_params *hw_params)
{
    int ret;
    unsigned int rate = params_rate(hw_params);
    snd_pcm_format_t format = params_format(hw_params);

    printk(KERN_INFO "raspdif_mod: hw_params: rate=%u, format=%d\n", rate, format);

    // Set buffer size and period size
    ret = snd_pcm_lib_malloc_pages(substream, params_buffer_bytes(hw_params));
    if (ret < 0)
        return ret;

    // TODO: Configure hardware (PCM, DMA, clock) based on rate and format
    // This is where the user-space logic will be ported.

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
