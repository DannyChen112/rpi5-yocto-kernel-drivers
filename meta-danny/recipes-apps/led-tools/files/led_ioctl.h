#ifndef LED_IOCTL_H
#define LED_IOCTL_H

#define LED_MAGIC    'L'
#define LED_ACT_ON   _IO(LED_MAGIC, 0)
#define LED_ACT_OFF  _IO(LED_MAGIC, 1)
#define LED_PWR_ON   _IO(LED_MAGIC, 2)
#define LED_PWR_OFF  _IO(LED_MAGIC, 3)
#endif