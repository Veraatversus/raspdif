/*
 * Minimal ALSA PCM kernel skeleton for raspdif (PoC)
 * - registers a simple PCM playback device
 * - provides a basic open/close/hw_params/trigger callbacks
 * - DOES NOT implement DMA or actual S/PDIF encoding
 *
 * This is a starting point for implementing a full S/PDIF driver.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/atomic.h>
#include <linux/sched.h>
#include <linux/platform_device.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/initval.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("raspdif-contrib");
MODULE_DESCRIPTION("raspdif_alsa - minimal ALSA PCM skeleton (PoC)");
MODULE_VERSION("0.1");

#define RASPDIF_PCM_NAME "raspdif_pcm"
#define RASPDIF_CARD_NAME "raspdif_card"

struct raspdif_dev {
    struct snd_card *card;
    struct snd_pcm *pcm;
    void *dma_area; /* simplified buffer pointer for PoC */
    size_t dma_size;
    size_t period_bytes;
    size_t buffer_bytes;
    atomic_t running;
    struct task_struct *worker;
    size_t hw_ptr_bytes; /* byte pointer */
    unsigned int rate;
    struct platform_device *pdev;
};

static int raspdif_pcm_open(struct snd_pcm_substream *substream)
{
    pr_info("raspdif_alsa: pcm open\n");
    return 0;
}

static int raspdif_pcm_close(struct snd_pcm_substream *substream)
{
    pr_info("raspdif_alsa: pcm close\n");
    return 0;
}

static int raspdif_pcm_hw_params(struct snd_pcm_substream *substream,
                                 struct snd_pcm_hw_params *hw_params)
{
    struct raspdif_dev *dev = substream->pcm->private_data;
    size_t buf_bytes = params_buffer_bytes(hw_params);
    size_t per_bytes = params_period_size(hw_params);

    pr_info("raspdif_alsa: hw_params buffer=%zu period=%zu\n", buf_bytes, per_bytes);

    /* allocate a simple buffer for PoC */
    dev->buffer_bytes = buf_bytes;
    dev->period_bytes = per_bytes;
    dev->rate = params_rate(hw_params);
    dev->dma_area = kzalloc(dev->buffer_bytes, GFP_KERNEL);
    if (!dev->dma_area)
        return -ENOMEM;
    dev->dma_size = dev->buffer_bytes;
    dev->hw_ptr_bytes = 0;
    return 0;
}

static int raspdif_pcm_hw_free(struct snd_pcm_substream *substream)
{
    struct raspdif_dev *dev = substream->pcm->private_data;
    pr_info("raspdif_alsa: hw_free\n");
    if (dev->dma_area) {
        kfree(dev->dma_area);
        dev->dma_area = NULL;
        dev->dma_size = 0;
    }
    dev->buffer_bytes = 0;
    dev->period_bytes = 0;
    dev->hw_ptr_bytes = 0;
    return 0;
}

static int raspdif_pcm_prepare(struct snd_pcm_substream *substream)
{
    struct raspdif_dev *dev = substream->pcm->private_data;
    pr_info("raspdif_alsa: prepare\n");
    /* reset pointer */
    dev->hw_ptr_bytes = 0;
    return 0;
}

static int raspdif_pcm_trigger(struct snd_pcm_substream *substream, int cmd)
{
    struct raspdif_dev *dev = substream->pcm->private_data;
    pr_info("raspdif_alsa: trigger cmd=%d\n", cmd);
    switch (cmd) {
    case SNDRV_PCM_TRIGGER_START:
        if (!atomic_read(&dev->running)) {
            atomic_set(&dev->running, 1);
            if (dev->worker)
                wake_up_process(dev->worker);
        }
        break;
    case SNDRV_PCM_TRIGGER_STOP:
        atomic_set(&dev->running, 0);
        break;
    default:
        return -EINVAL;
    }
    return 0;
}

static snd_pcm_uframes_t raspdif_pcm_pointer(struct snd_pcm_substream *substream)
{
    struct raspdif_dev *dev = substream->pcm->private_data;
    /* assume 16-bit mono for PoC => 2 bytes/frame */
    return dev->hw_ptr_bytes / 2;
}

/* Worker: simulate DMA consumption by advancing hw_ptr_bytes at sample rate */
static int raspdif_worker_fn(void *data)
{
    struct raspdif_dev *dev = data;
    unsigned int period_ms = 10;

    if (dev->rate && dev->period_bytes)
        period_ms = (dev->period_bytes * 1000) / (dev->rate * 2); /* ms */

    while (!kthread_should_stop()) {
        if (!atomic_read(&dev->running)) {
            set_current_state(TASK_INTERRUPTIBLE);
            schedule();
            continue;
        }

        /* advance pointer by one period (bytes) */
        if (dev->period_bytes && dev->buffer_bytes) {
            dev->hw_ptr_bytes += dev->period_bytes;
            if (dev->hw_ptr_bytes >= dev->buffer_bytes)
                dev->hw_ptr_bytes = 0;
        }

        /* sleep for period duration */
        msleep(period_ms);
    }
    return 0;
}

static const struct snd_pcm_ops raspdif_pcm_ops = {
    .open = raspdif_pcm_open,
    .close = raspdif_pcm_close,
    .ioctl = snd_pcm_lib_ioctl,
    .hw_params = raspdif_pcm_hw_params,
    .hw_free = raspdif_pcm_hw_free,
    .prepare = raspdif_pcm_prepare,
    .trigger = raspdif_pcm_trigger,
    .pointer = raspdif_pcm_pointer,
};

static int raspdif_create_pcm(struct raspdif_dev *dev)
{
    int ret;
    ret = snd_pcm_new(dev->card, RASPDIF_PCM_NAME, 0, 1, 0, &dev->pcm);
    if (ret < 0)
        return ret;

    dev->pcm->info_flags = 0;

    snd_pcm_set_ops(dev->pcm, SNDRV_PCM_STREAM_PLAYBACK, &raspdif_pcm_ops);

    dev->pcm->private_data = dev;

    snd_pcm_lib_preallocate_pages_for_all(dev->pcm, SNDRV_DMA_TYPE_CONTINUOUS,
                                         dev->card->dev,
                                         64*1024, 64*1024);
    return 0;
}

static struct raspdif_dev *global_dev;

static int __init raspdif_alsa_init(void)
{
    int ret;
    struct raspdif_dev *dev;

    pr_info("raspdif_alsa: init\n");

    dev = kzalloc(sizeof(*dev), GFP_KERNEL);
    if (!dev)
        return -ENOMEM;

    atomic_set(&dev->running, 0);

    /* create a simple platform device to act as parent device for the sound card */
    dev->pdev = platform_device_register_simple("raspdif_pdev", -1, NULL, 0);
    if (IS_ERR(dev->pdev)) {
        ret = PTR_ERR(dev->pdev);
        goto err_card;
    }

    ret = snd_card_new(&dev->pdev->dev, -1, RASPDIF_CARD_NAME, THIS_MODULE, 0, &dev->card);
    if (ret < 0)
        goto err_card;

    ret = raspdif_create_pcm(dev);
    if (ret < 0)
        goto err_pcm;

    ret = snd_card_register(dev->card);
    if (ret < 0)
        goto err_register;

    /* create worker thread but keep it sleeping until start */
    dev->worker = kthread_create(raspdif_worker_fn, dev, "raspdif_worker");
    if (IS_ERR(dev->worker)) {
        ret = PTR_ERR(dev->worker);
        goto err_register;
    }

    global_dev = dev;
    pr_info("raspdif_alsa: card registered\n");
    return 0;

err_register:
    /* fallthrough */
err_pcm:
    snd_card_free(dev->card);
err_card:
    kfree(dev);
    return ret;
}

static void __exit raspdif_alsa_exit(void)
{
    pr_info("raspdif_alsa: exit\n");
    if (global_dev) {
        if (global_dev->worker)
            kthread_stop(global_dev->worker);
        if (global_dev->card)
            snd_card_free(global_dev->card);
        if (global_dev->pdev)
            platform_device_unregister(global_dev->pdev);
        kfree(global_dev);
        global_dev = NULL;
    }
}

module_init(raspdif_alsa_init);
module_exit(raspdif_alsa_exit);
