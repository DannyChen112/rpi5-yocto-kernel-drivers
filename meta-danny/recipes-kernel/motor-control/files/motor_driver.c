#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include "motor_ioctl.h"
#include <linux/atomic.h>
#include <linux/uaccess.h>
#include <linux/hrtimer.h>
#include <linux/interrupt.h>

#define PWM_PERIOD_US 1000
#define MOTOR_GPIO_IN1 586  /* BCM17, RP1 base 569 + 17 */
#define MOTOR_GPIO_IN2 596  /* BCM27, RP1 base 569 + 27 */
#define MOTOR_GPIO_ENA 591  /* BCM22, RP1 base 569 + 22 */

#define MOTOR_GPIO_ENCODER_A  592  /* BCM23, RP1 base 569 + 23 */
#define MOTOR_GPIO_ENCODER_B  593  /* BCM24, RP1 base 569 + 24 */

#define ENCODER_CPR 692
#define SPEED_SAMPLE_PERIOD_MS 100


static atomic_t motor_duty;
static atomic64_t tick_count;
static struct hrtimer motor_timer;

static struct hrtimer speed_timer;      
static atomic64_t last_tick_count;
static atomic_t current_deg_per_sec;
static int encoder_irq;
static bool ena_is_on;


static enum hrtimer_restart motor_timer_cb(struct hrtimer *timer)
{
    int duty = atomic_read(&motor_duty);
    int w_t;
    if (ena_is_on == false){
        gpio_set_value(MOTOR_GPIO_ENA, 1);
        w_t = PWM_PERIOD_US * duty / 100;
        ena_is_on = true;
    } else {
        gpio_set_value(MOTOR_GPIO_ENA, 0);
        w_t = PWM_PERIOD_US * (100 - duty) / 100;
        ena_is_on = false;
    }
    hrtimer_forward_now(timer, ns_to_ktime(w_t * NSEC_PER_USEC));
    return HRTIMER_RESTART;
}

static irqreturn_t encoder_isr(int irq, void *dev_id)
{
    int B_value = gpio_get_value(MOTOR_GPIO_ENCODER_B);
    if (B_value == 0){
        atomic64_inc(&tick_count);
    }
    else{
        atomic64_dec(&tick_count);
    }
    return IRQ_HANDLED;
}

static enum hrtimer_restart speed_timer_cb(struct hrtimer *timer)
{
    long long current_tick = atomic64_read(&tick_count);
    long long delta = current_tick - atomic64_read(&last_tick_count);
    atomic64_set(&last_tick_count, current_tick);

    int deg_per_sec = delta * 360 * 1000 / (ENCODER_CPR * SPEED_SAMPLE_PERIOD_MS);
    atomic_set(&current_deg_per_sec, deg_per_sec);

    hrtimer_forward_now(timer, ns_to_ktime(SPEED_SAMPLE_PERIOD_MS * NSEC_PER_MSEC));
    return HRTIMER_RESTART;
}

static int motor_open(struct inode *inode, struct file *file) { return 0; }
static int motor_release(struct inode *inode, struct file *file) { return 0; }

static long motor_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    switch (cmd) {
    case MOTOR_CMD_FORWARD:
        gpio_set_value(MOTOR_GPIO_IN1, 1);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        hrtimer_start(&motor_timer, ns_to_ktime(PWM_PERIOD_US * NSEC_PER_USEC), HRTIMER_MODE_REL);
        return 0;
    case MOTOR_CMD_BACKWARD:
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 1);
        hrtimer_start(&motor_timer, ns_to_ktime(PWM_PERIOD_US * NSEC_PER_USEC), HRTIMER_MODE_REL);
        return 0;
    case MOTOR_CMD_BRAKE:
        hrtimer_cancel(&motor_timer);
        gpio_set_value(MOTOR_GPIO_ENA, 1);
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        return 0;
    case MOTOR_CMD_COAST:
        hrtimer_cancel(&motor_timer);
        gpio_set_value(MOTOR_GPIO_ENA, 0);
        gpio_set_value(MOTOR_GPIO_IN1, 0);
        gpio_set_value(MOTOR_GPIO_IN2, 0);
        return 0;
    case MOTOR_CMD_SET_SPEED: {
        int duty;
        if (copy_from_user(&duty, (int __user *)arg, sizeof(duty)))
            return -EFAULT;
        atomic_set(&motor_duty, duty);
        return 0;
    }
    case MOTOR_CMD_GET_ENCODER: {
        struct encoder_status status;
        status.tick_count = atomic64_read(&tick_count);
        status.deg_per_sec = atomic_read(&current_deg_per_sec);
        status.cumulative_deg = status.tick_count * 360 / ENCODER_CPR;
        status.angle_deg = status.cumulative_deg % 360;
        if (status.angle_deg < 0){
            status.angle_deg = status.angle_deg + 360;
        }
        
        if (copy_to_user((struct encoder_status __user *)arg, &status, sizeof(status)))
            return -EFAULT;
        return 0;
    }
    case MOTOR_CMD_RESET_TICKS:
        atomic64_set(&tick_count, 0);
        atomic64_set(&last_tick_count, 0);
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
    hrtimer_init(&motor_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    motor_timer.function = motor_timer_cb;

    hrtimer_init(&speed_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    speed_timer.function = speed_timer_cb;
    hrtimer_start(&speed_timer, ns_to_ktime(SPEED_SAMPLE_PERIOD_MS * NSEC_PER_MSEC), HRTIMER_MODE_REL);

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
    atomic_set(&motor_duty, 0);

    ret = gpio_request(MOTOR_GPIO_ENCODER_A, "motor_encoder_a");
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        gpio_free(MOTOR_GPIO_ENA);
        return ret;
    }
    gpio_direction_input(MOTOR_GPIO_ENCODER_A);
    encoder_irq = gpio_to_irq(MOTOR_GPIO_ENCODER_A);
    ret = request_irq(encoder_irq, encoder_isr, IRQF_TRIGGER_RISING, "encoder_a_irq", NULL);
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        gpio_free(MOTOR_GPIO_ENA);
        gpio_free(MOTOR_GPIO_ENCODER_A);
        return ret;
    }

    ret = gpio_request(MOTOR_GPIO_ENCODER_B, "motor_encoder_b");
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        gpio_free(MOTOR_GPIO_ENA);
        gpio_free(MOTOR_GPIO_ENCODER_A);
        free_irq(encoder_irq, NULL);
        return ret;
    }
    gpio_direction_input(MOTOR_GPIO_ENCODER_B);

    ret = misc_register(&motor_misc);
    if (ret) {
        gpio_free(MOTOR_GPIO_IN1);
        gpio_free(MOTOR_GPIO_IN2);
        gpio_free(MOTOR_GPIO_ENA);
        gpio_free(MOTOR_GPIO_ENCODER_A);
        gpio_free(MOTOR_GPIO_ENCODER_B);
        free_irq(encoder_irq, NULL);
        return ret;
    }

    pr_info("motor_driver: /dev/motor ready\n");
    return 0;
}

static void __exit motor_exit(void)
{
    hrtimer_cancel(&motor_timer);
    hrtimer_cancel(&speed_timer);
    misc_deregister(&motor_misc);
    gpio_free(MOTOR_GPIO_IN1);
    gpio_free(MOTOR_GPIO_IN2);
    gpio_free(MOTOR_GPIO_ENA);
    gpio_free(MOTOR_GPIO_ENCODER_A);
    gpio_free(MOTOR_GPIO_ENCODER_B);
    free_irq(encoder_irq, NULL);
}

module_init(motor_init);
module_exit(motor_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("motor control via ioctl");
