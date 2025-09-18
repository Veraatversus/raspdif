#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/errno.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("raspdif-contrib");
MODULE_DESCRIPTION("raspdif_gpio - simple GPIO toggler (PoC for S/PDIF output experimentation)");
MODULE_VERSION("0.1");

static int gpio_num = 21;
module_param(gpio_num, int, 0444);
MODULE_PARM_DESC(gpio_num, "GPIO number to toggle (BCM numbering). Default=21");

static unsigned int frequency = 1000; /* Hz for square wave */
module_param(frequency, uint, 0444);
MODULE_PARM_DESC(frequency, "Output frequency (Hz) for PoC square-wave generator");

static struct hrtimer toggle_timer;
static ktime_t timer_interval;
static bool gpio_state = false;

static enum hrtimer_restart toggle_timer_callback(struct hrtimer *timer)
{
    gpio_state = !gpio_state;
    gpio_set_value(gpio_num, gpio_state);

    hrtimer_forward_now(&toggle_timer, timer_interval);
    return HRTIMER_RESTART;
}

static int __init raspdif_gpio_init(void)
{
    int ret;

    pr_info("raspdif_gpio: init, gpio=%d freq=%u\n", gpio_num, frequency);

    ret = gpio_request(gpio_num, "raspdif_gpio");
    if (ret) {
        pr_err("raspdif_gpio: failed to request gpio %d: %d\n", gpio_num, ret);
        return ret;
    }

    ret = gpio_direction_output(gpio_num, 0);
    if (ret) {
        pr_err("raspdif_gpio: failed to set gpio %d as output: %d\n", gpio_num, ret);
        gpio_free(gpio_num);
        return ret;
    }

    if (frequency == 0) {
        pr_warn("raspdif_gpio: frequency is 0, nothing to start\n");
        return 0;
    }

    /* period for full wave in ns, we toggle on half-period */
    {
        u64 half_ns = (u64)NSEC_PER_SEC / (frequency * 2);
        timer_interval = ktime_set(0, (s64)half_ns);
    }

    hrtimer_init(&toggle_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    toggle_timer.function = toggle_timer_callback;
    hrtimer_start(&toggle_timer, timer_interval, HRTIMER_MODE_REL);

    pr_info("raspdif_gpio: started timer (half-period %lld ns)\n", (long long)ktime_to_ns(timer_interval));

    return 0;
}

static void __exit raspdif_gpio_exit(void)
{
    pr_info("raspdif_gpio: exit\n");
    hrtimer_cancel(&toggle_timer);
    gpio_set_value(gpio_num, 0);
    gpio_free(gpio_num);
}

module_init(raspdif_gpio_init);
module_exit(raspdif_gpio_exit);
