#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <signal.h>

#define I2C_ADDR     0x68
#define WHO_AM_I     0x75
#define PWR_MGMT_1   0x6b
#define ACCEL_XOUT_H 0x3b
#define GYRO_XOUT_H  0x43

static int fd;
static volatile sig_atomic_t running = 1;

static void handle_sigint(int sig) {
    running = 0;
}

static void write_reg(unsigned char reg, unsigned char val) {
    unsigned char buf[2] = {reg, val};
    write(fd, buf, 2);
}

/* Read 2 consecutive bytes starting at a register and combine them into a signed 16-bit value */
static short read_word(unsigned char reg) {
    unsigned char buf[2];
    write(fd, &reg, 1);
    read(fd, buf, 2);
    return (short)((buf[0] << 8) | buf[1]);
}

int main() {
    fd = open("/dev/i2c-1", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    if (ioctl(fd, I2C_SLAVE, I2C_ADDR) < 0) { perror("ioctl"); return 1; }

    unsigned char reg = WHO_AM_I;
    write(fd, &reg, 1);
    unsigned char val;
    read(fd, &val, 1);
    printf("WHO_AM_I = 0x%02x\n", val);

    write_reg(PWR_MGMT_1, 0);   /* wake the sensor up (clear sleep mode) */

    signal(SIGINT, handle_sigint);

    while (running) {
        short ax = read_word(ACCEL_XOUT_H);
        short ay = read_word(ACCEL_XOUT_H + 2);
        short az = read_word(ACCEL_XOUT_H + 4);
        short gx = read_word(GYRO_XOUT_H);
        short gy = read_word(GYRO_XOUT_H + 2);
        short gz = read_word(GYRO_XOUT_H + 4);

        printf("accel: x=%.3f g   y=%.3f g   z=%.3f g   gyro: x=%.3f y=%.3f z=%.3f dps\n",
               ax / 16384.0, ay / 16384.0, az / 16384.0,
               gx / 131.0, gy / 131.0, gz / 131.0);

        usleep(200000);   /* sample every 200 ms */
    }

    printf("\nCtrl+C received, exiting\n");
    close(fd);
    return 0;
}