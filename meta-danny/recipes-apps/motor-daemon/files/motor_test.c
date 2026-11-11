#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdlib.h>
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
    } else if (argc == 3 && strcmp(argv[1], "speed") == 0) {
        int duty = atoi(argv[2]);
        ioctl(fd, MOTOR_CMD_SET_SPEED, &duty);
        printf("speed=%d\n", duty);
    } else if (argc == 2 && strcmp(argv[1], "encoder") == 0) {
    struct encoder_status status;
    ioctl(fd, MOTOR_CMD_GET_ENCODER, &status);
    printf("tick_count=%lld deg_per_sec=%d angle_deg=%d cumulative_deg=%d\n",
           status.tick_count, status.deg_per_sec, status.angle_deg, status.cumulative_deg);
    } else if (argc == 2 && strcmp(argv[1], "reset") == 0) {
        ioctl(fd, MOTOR_CMD_RESET_TICKS);
        printf("tick = 0\n");
    } else {
        printf("forward, backward, brake, coast\n");
    }

    close(fd);
    return 0;
}