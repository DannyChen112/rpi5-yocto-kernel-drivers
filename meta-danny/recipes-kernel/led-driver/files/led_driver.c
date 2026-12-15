#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/leds.h>
#include "led_ioctl.h"

static struct led_trigger act_trigger_obj = {
    .name = "ioctl-led-act",
};
static struct led_trigger pwr_trigger_obj = {
    .name = "ioctl-led-pwr",
};

static int led_open(struct inode *inode, struct file *file) { return 0; }
static int led_release(struct inode *inode, struct file *file) { return 0; }

static long led_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    switch (cmd) {
    case LED_ACT_ON:
        led_trigger_event(&act_trigger_obj, LED_OFF);   /* active-low: 0 = on */
        return 0;
    case LED_ACT_OFF:
        led_trigger_event(&act_trigger_obj, LED_FULL);  /* active-low: 1 = off */
        return 0;
    case LED_PWR_ON:
        led_trigger_event(&pwr_trigger_obj, LED_FULL);   /* active-high: 1 = on */
        return 0;
    case LED_PWR_OFF:
        led_trigger_event(&pwr_trigger_obj, LED_OFF);   /* active-high: 0 = off */
        return 0;
    default:
        return -ENOTTY;
    }
}

static const struct file_operations led_fops = {
    .owner          = THIS_MODULE,
    .open           = led_open,
    .release        = led_release,
    .unlocked_ioctl = led_ioctl,
};

static struct miscdevice led_misc = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "led",
    .fops  = &led_fops,
    .mode  = 0666,
};

static int __init led_init(void)
{
    int ret;


    ret = led_trigger_register(&act_trigger_obj);
    if (ret) {
        return ret;
    }
        
    ret = led_trigger_register(&pwr_trigger_obj);
    if (ret) {
        led_trigger_unregister(&act_trigger_obj);
        return ret;
    }

    ret = misc_register(&led_misc);
    if (ret) {
        led_trigger_unregister(&act_trigger_obj);
        led_trigger_unregister(&pwr_trigger_obj);
        return ret;
    }

    pr_info("led_driver: /dev/led ready\n");
    pr_info("led_driver: echo ioctl-led-act > /sys/class/leds/ACT/trigger\n");
    pr_info("led_driver: echo ioctl-led-pwr > /sys/class/leds/PWR/trigger\n");
    return 0;
}

static void __exit led_exit(void)
{
    misc_deregister(&led_misc);
    led_trigger_unregister(&pwr_trigger_obj);
    led_trigger_unregister(&act_trigger_obj);
}

module_init(led_init);
module_exit(led_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ACT LED character device via ioctl");
