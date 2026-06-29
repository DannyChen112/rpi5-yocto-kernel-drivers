#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "led_ioctl.h"

int main(int argc, char *argv[])
{
    int fd = open("/dev/led", O_RDWR);
    if (fd < 0) {
        perror("open /dev/led");
        return 1;
    }

    if (argc == 2 && strcmp(argv[1], "on") == 0) {
        ioctl(fd, LED_ACT_ON);
        printf("LED ON\n");
    } else if (argc == 2 && strcmp(argv[1], "off") == 0) {
        ioctl(fd, LED_ACT_OFF);
        printf("LED OFF\n");
    } else {
        for (int i = 0; i < 3; i++) {
            printf("ON\n");  ioctl(fd, LED_ACT_ON);  sleep(1);
            printf("OFF\n"); ioctl(fd, LED_ACT_OFF); sleep(1);
        }
    }

    close(fd);
    return 0;
}
