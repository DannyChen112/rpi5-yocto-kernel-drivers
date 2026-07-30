#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include "motor_ioctl.h"

#define MOTOR_GPIO_IN1 586  /* BCM17, RP1 base 569 + 17 */
#define MOTOR_GPIO_IN2 596  /* BCM27, RP1 base 569 + 27 */
#define MOTOR_GPIO_ENA 591  /* BCM22, RP1 base 569 + 22 */

static int motor_open(struct inode *inode, struct file *file) { return 0; }
static int motor_release(struct inode *inode, struct file *file) { return 0; }

static long motor_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    switch (cmd) {
    case MOTOR_CMD_FORWARD:
        gpio_set_value(MOTOR_GPIO_ENA, 1);
        gpio_set_value(MOTOR_GPIO_IN1, 1);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        return 0;
    case MOTOR_CMD_BACKWARD:
        gpio_set_value(MOTOR_GPIO_ENA, 1);
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 1);
        return 0;
    case MOTOR_CMD_BRAKE:
        gpio_set_value(MOTOR_GPIO_ENA, 1);
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        return 0;
    case MOTOR_CMD_COAST:
        gpio_set_value(MOTOR_GPIO_ENA, 0);
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        return 0;
    default:
        return -ENOTTY;
    }
}

static const struct file_operations motor_fops = {
    .owner          = THIS_MODULE,
    .open           = motor_open,
    .release        = motor_release,
    .unlocked_ioctl = motor_ioctl,
};

static struct miscdevice motor_misc = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "motor",
    .fops  = &motor_fops,
    .mode  = 0666,
};

static int __init motor_init(void)
{
    int ret;

    ret = gpio_request(MOTOR_GPIO_IN1, "motor_in1");
    if (ret) {
        return ret;
    }
    gpio_direction_output(MOTOR_GPIO_IN1, 0);

    ret = gpio_request(MOTOR_GPIO_IN2, "motor_in2");
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        return ret;
    }
    gpio_direction_output(MOTOR_GPIO_IN2, 0);

    ret = gpio_request(MOTOR_GPIO_ENA, "motor_ena");
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        return ret;
    }
    gpio_direction_output(MOTOR_GPIO_ENA, 0);

    ret = misc_register(&motor_misc);
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        gpio_free(MOTOR_GPIO_ENA);
        return ret;
    }

    pr_info("motor_driver: /dev/motor ready\n");
    return 0;
}

static void __exit motor_exit(void)
{
    misc_deregister(&motor_misc);
    gpio_free(MOTOR_GPIO_IN1);
    gpio_free(MOTOR_GPIO_IN2);
    gpio_free(MOTOR_GPIO_ENA);
}

module_init(motor_init);
module_exit(motor_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("motor control via ioctl");
