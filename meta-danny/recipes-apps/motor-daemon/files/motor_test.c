#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "motor_ioctl.h"

int main(int argc, char *argv[])
{
    int fd = open("/dev/motor", O_RDWR);
    if (fd < 0) {
        perror("open /dev/motor");
        return 1;
    }

    if (argc == 2 && strcmp(argv[1], "forward") == 0) {
        ioctl(fd, MOTOR_CMD_FORWARD);
        printf("forward\n");
    } else if (argc == 2 && strcmp(argv[1], "backward") == 0) {
        ioctl(fd, MOTOR_CMD_BACKWARD);
        printf("backward\n");
    } else if (argc == 2 && strcmp(argv[1], "brake") == 0) {
        ioctl(fd, MOTOR_CMD_BRAKE);
        printf("brake\n");
    } else if (argc == 2 && strcmp(argv[1], "coast") == 0) {
        ioctl(fd, MOTOR_CMD_COAST);
        printf("coast\n");
    } else {
        printf("forward, backward, brake, coast\n");
    }

    close(fd);
    return 0;
}